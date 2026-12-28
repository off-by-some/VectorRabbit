#include "proposals.hpp"

#include <queue>

#include "fitting.hpp"

namespace {

constexpr f64 SHORTEST_OUTLINE = 2;  // pixels: there is nothing to see in less
constexpr f64 SHARP_TURN = .6;       // radians between pieces, from where it is a corner
constexpr f64 SHORTEST_LINE = 3;     // pixels, among curves
constexpr f64 CORNER_REACH = 3;      // pixels from the outline to where its lines meet

// Points along the curves, half a pixel apart or closer.
std::vector<Point> sample(const Curves &curves) {
  std::vector<Point> points{curves[0].start};
  for (const Bezier &curve : curves) {
    int count = std::max(8, static_cast<int>(length(curve.end - curve.start) * 2));
    for (int i = 1; i <= count; i++) points.push_back(curve.at(static_cast<f64>(i) / count));
  }
  return points;
}

f64 total_length(const std::vector<Point> &points) {
  f64 total = 0;
  for (std::size_t i = 1; i < points.size(); i++) total += length(points[i] - points[i - 1]);
  return total;
}

// The same line through `count` + 1 points at equal distances.
std::vector<Point> space_evenly(const std::vector<Point> &points, f64 total, int count) {
  std::vector<Point> even{points[0]};
  f64 passed = 0;
  std::size_t next = 1;
  for (int i = 1; i < count; i++) {
    f64 wanted = total * i / count;
    for (;; next++) {
      Point step = points[next] - points[next - 1];
      f64 distance = length(step);
      if (passed + distance >= wanted || next + 1 >= points.size()) {
        f64 part = distance > 0 ? (wanted - passed) / distance : 0;
        even.push_back(points[next - 1] + step * std::min(part, 1.));
        break;
      }
      passed += distance;
    }
  }
  even.push_back(points.back());
  return even;
}

// ------------------------------------------------------------------------- round shapes

// The circle or ellipse with the same area, center and, for an ellipse, second moments.
std::optional<Round> round_like(const std::vector<Point> &points, Round::Kind kind) {
  const Point origin = points[0];
  // Calls visit(a, b, cross product) for every side, as seen from `from`.
  auto each_side = [&](Point from, auto visit) {
    for (std::size_t i = 0; i + 1 < points.size(); i++) {
      Point a = points[i] - origin - from, b = points[i + 1] - origin - from;
      visit(a, b, a.x * b.y - a.y * b.x);
    }
  };
  f64 area = 0;
  Point center = {0, 0};
  each_side({0, 0}, [&](Point a, Point b, f64 cross) {
    area += cross / 2;
    center.x += (a.x + b.x) * cross / 6;
    center.y += (a.y + b.y) * cross / 6;
  });
  if (std::fabs(area) < 1) return {};
  center = {center.x / area, center.y / area};

  const f64 way = area < 0 ? -1 : 1;
  const Point middle = {center.x + origin.x, center.y + origin.y};
  if (kind == Round::Kind::Circle) {
    f64 radius = std::sqrt(std::fabs(area) / M_PI);
    return Round{kind, middle, radius, way * radius, 0};
  }

  f64 xx = 0, xy = 0, yy = 0;
  each_side(center, [&](Point a, Point b, f64 cross) {
    xx += cross * (a.x * a.x + a.x * b.x + b.x * b.x) / 12;
    yy += cross * (a.y * a.y + a.y * b.y + b.y * b.y) / 12;
    xy += cross * (a.x * b.y + 2 * a.x * a.y + 2 * b.x * b.y + b.x * a.y) / 24;
  });
  xx /= area;
  xy /= area;
  yy /= area;
  f64 mean = (xx + yy) / 2;
  f64 difference = std::sqrt(std::max(0., (xx - yy) * (xx - yy) / 4 + xy * xy));
  return Round{kind, middle, 2 * std::sqrt(mean + difference),
               way * 2 * std::sqrt(std::max(mean - difference, .01)),
               .5 * std::atan2(2 * xy, xx - yy)};
}

// --------------------------------------------------------------------- nearly straight pieces

struct Piece {
  int from, to;       // points; in a closed outline `to` may go on past its last point
  f64 squared_error;  // of all points to the line
  Point center, direction;
};

// Sums over the first points of an outline, so that a line through any run of them is quick to fit.
struct Moments {
  f64 x, y, xx, xy, yy;
};

// Where two pieces would meet if they went on, unless that is far away or they are nearly parallel.
std::optional<Point> meeting_point(const Piece &a, const Piece &b, Point near) {
  f64 cross = a.direction.x * b.direction.y - a.direction.y * b.direction.x;
  if (std::fabs(cross) < .08) return {};
  Point between = b.center - a.center;
  f64 along = (between.x * b.direction.y - between.y * b.direction.x) / cross;
  Point meeting = a.center + a.direction * along;
  if (!(length(meeting - near) < CORNER_REACH)) return {};
  return meeting;
}

// Neighbors merge, cheapest first, while one line still fits both.
class PieceFinder {
 public:
  // The points are `spacing` apart. A closed outline repeats its first one at the end.
  PieceFinder(const std::vector<Point> &points, bool closed)
      : points_(points), closed_(closed), count_(static_cast<int>(points.size()) - 1) {
    // Closed outlines are summed twice around, so that a piece can go on past the start.
    const int summed = closed ? 2 * count_ : count_;
    sums_.assign(summed + 2, {});
    for (int i = 0; i <= summed; i++) {
      Point p = point(i) - points[0];
      const Moments &s = sums_[i];
      sums_[i + 1] = {s.x + p.x, s.y + p.y, s.xx + p.x * p.x, s.xy + p.x * p.y, s.yy + p.y * p.y};
    }
  }

  std::vector<Piece> find(f64 wobble, int fewest) && {
    f64 total = total_length(points_), spacing = total / count_;
    most_cost_ = 8 * wobble * wobble / spacing;
    for (int i = 0; i < count_; i++) {
      links_.push_back({fit(i, i + 1), i ? i - 1 : closed_ ? count_ - 1 : NONE,
                        i + 1 < count_ ? i + 1 : closed_ ? 0 : NONE});
    }
    for (int i = 0; i < count_; i++) consider(i);
    int left = count_;
    while (!merges_.empty() && left > (closed_ ? fewest : 1)) {
      Merge merge = merges_.top();
      merges_.pop();
      if (!still_valid(merge)) continue;
      apply(merge.piece);
      left--;
    }

    std::vector<Piece> pieces;
    int i = 0;
    while (links_[i].merged_away) i++;
    for (; i != NONE && static_cast<int>(pieces.size()) < left; i = links_[i].next) {
      pieces.push_back(links_[i].piece);
    }
    return pieces;
  }

 private:
  static constexpr int NONE = -1;

  struct Link {
    Piece piece;
    int previous, next;
    int version = 0;  // goes up when the piece changes, which makes merges found before it stale
    bool merged_away = false;
  };
  struct Merge {  // of a piece with the next one
    f64 cost;
    int piece, version, next_version;

    bool operator<(const Merge &other) const { return cost > other.cost; }  // cheapest on top
  };

  Point point(int i) const { return points_[closed_ ? i % count_ : i]; }

  Piece fit(int from, int to) const {
    const f64 count = to - from + 1;
    const Moments &a = sums_[from], &b = sums_[to + 1];
    f64 x = (b.x - a.x) / count, y = (b.y - a.y) / count;
    f64 xx = (b.xx - a.xx) / count - x * x, xy = (b.xy - a.xy) / count - x * y;
    f64 yy = (b.yy - a.yy) / count - y * y;
    Point direction = polar(.5 * std::atan2(2 * xy, xx - yy));
    if (dot(point(to) - point(from), direction) < 0) direction = direction * -1.;
    f64 mean = (xx + yy) / 2;
    f64 difference = std::sqrt(std::max(0., (xx - yy) * (xx - yy) / 4 + xy * xy));
    return {from, to, std::max(0., mean - difference) * count, Point{x, y} + points_[0], direction};
  }

  // Where the piece after `piece` ends, counted on past the end of a closed outline.
  int end_of_next(const Piece &piece, const Piece &next) const {
    return next.to <= piece.from ? next.to + count_ : next.to;
  }

  void consider(int i) {
    const Link &link = links_[i];
    if (link.next == NONE || link.next == i) return;
    const Link &next = links_[link.next];
    int to = end_of_next(link.piece, next.piece);
    if (to - link.piece.from > count_) return;
    f64 cost = fit(link.piece.from, to).squared_error - link.piece.squared_error -
               next.piece.squared_error;
    if (cost < most_cost_) merges_.push({cost, i, link.version, next.version});
  }

  bool still_valid(const Merge &merge) const {
    const Link &link = links_[merge.piece];
    return !link.merged_away && link.version == merge.version && link.next != NONE &&
           links_[link.next].version == merge.next_version;
  }

  void apply(int i) {
    Link &link = links_[i], &next = links_[link.next];
    link.piece = fit(link.piece.from, end_of_next(link.piece, next.piece));
    link.version++;
    next.merged_away = true;
    link.next = next.next;
    if (link.next != NONE) links_[link.next].previous = i;
    consider(i);
    if (link.previous != NONE) consider(link.previous);
  }

  const std::vector<Point> &points_;
  bool closed_;
  int count_;
  std::vector<Moments> sums_;
  f64 most_cost_ = 0;
  std::vector<Link> links_;
  std::priority_queue<Merge> merges_;
};

// ----------------------------------------------------------------------------- redrawing

class Redrawer {
 public:
  // The points are `spacing` apart.
  Redrawer(const std::vector<Point> &points, f64 spacing, bool closed, const Redraw &how)
      : points_(points),
        spacing_(spacing),
        closed_(closed),
        how_(how),
        pieces_(PieceFinder(points, closed).find(how.wobble, how.fewest_pieces)),
        count_(static_cast<int>(pieces_.size())) {
    choose_lines();
    place_knots();
  }

  std::optional<Chain> redraw() && {
    bool any_line = false;
    const int start = first_piece();
    for (int done = 0; done < count_;) {
      int i = (start + done) % count_;
      if (!line_[i]) {
        done = add_curves(start, done);
        continue;
      }
      bool goes_on = done || closed_;
      add(knots_[i], Segment{}, !corner_[i] && goes_on && !line_[before(i)]);
      any_line = true;
      done++;
    }
    if (how_.pieces == Redraw::Pieces::Mixed && !any_line) return {};  // the same as curves only
    // Lines need three sides to enclose anything, but one curve can.
    std::size_t fewest = any_line && how_.pieces == Redraw::Pieces::Lines ? 3 : 1;
    if (chain_.segments.size() < (closed_ ? fewest : 1)) return {};
    if (!closed_) chain_.smooth[0] = 0;
    return std::move(chain_);
  }

 private:
  int before(int i) const { return (i + count_ - 1) % count_; }
  int after(int i) const { return (i + 1) % count_; }
  Point point(int i) const { return points_[closed_ ? i % (points_.size() - 1) : i]; }
  f64 turn_after(int i) const {
    return std::fabs(
        wrap(angle_of(pieces_[after(i)].direction) - angle_of(pieces_[i].direction)));
  }

  void choose_lines() {
    line_.assign(count_, how_.pieces == Redraw::Pieces::Lines);
    if (how_.pieces != Redraw::Pieces::Mixed) return;
    constexpr f64 NO_NEIGHBOR = 1e9;
    auto size = [&](int i) -> f64 { return pieces_[i].to - pieces_[i].from; };
    for (int i = 0; i < count_; i++) {
      bool has_previous = i || closed_, has_next = i + 1 < count_ || closed_;
      f64 own = size(i);
      f64 previous = has_previous ? size(before(i)) : NO_NEIGHBOR;
      f64 next = has_next ? size(after(i)) : NO_NEIGHBOR;
      f64 shortest = std::min(previous, next);
      bool corner_before = has_previous && turn_after(before(i)) > SHARP_TURN;
      bool corner_after = has_next && turn_after(i) > SHARP_TURN;
      // A curve falls apart in pieces of about the same length. A line stands out between them, or
      // runs from corner to corner.
      line_[i] = own * spacing_ > SHORTEST_LINE &&
                 (own > 2.5 * shortest || (corner_before && corner_after) ||
                  ((corner_before || corner_after) && own > 1.5 * shortest) ||
                  (!has_previous && !has_next));
    }
  }

  // Knots are where neighboring pieces meet.
  void place_knots() {
    knots_.resize(count_ + 1);
    corner_.assign(count_ + 1, 0);
    for (int i = 0; i <= count_; i++) {
      if (!closed_ && (i == 0 || i == count_)) {
        knots_[i] = i ? points_.back() : points_[0];
        continue;
      }
      int next = i % count_, previous = before(next);
      bool between_lines = line_[previous] && line_[next];
      corner_[i] = turn_after(previous) > (between_lines ? 0 : SHARP_TURN);
      knots_[i] = point(pieces_[next].from);
      if (between_lines || corner_[i]) {
        knots_[i] = meeting_point(pieces_[previous], pieces_[next], knots_[i]).value_or(knots_[i]);
      }
    }
  }

  // Curves must not start in the middle of a smooth part.
  int first_piece() const {
    if (!closed_) return 0;
    for (int i = 0; i < count_; i++) {
      if (corner_[i] || line_[i]) return i;
    }
    return 0;
  }

  void add(Point knot, Segment segment, bool smooth) {
    chain_.knots.push_back(knot);
    chain_.segments.push_back(segment);
    chain_.smooth.push_back(smooth);
  }

  // Draws curves over all pieces up to the next line or corner. Returns how many pieces are done.
  int add_curves(int start, int done) {
    const int first = (start + done) % count_;
    std::vector<Point> run;
    int end = done, last;
    do {
      last = (start + end) % count_;
      for (int j = pieces_[last].from; j < pieces_[last].to; j++) run.push_back(point(j));
      end++;
    } while (end < count_ && !line_[(start + end) % count_] && !corner_[(start + end) % count_]);
    run.push_back(point(pieces_[last].to));
    run.front() = knots_[first];
    run.back() = closed_ && last + 1 == count_ ? knots_[0] : knots_[last + 1];

    const int size = static_cast<int>(run.size()), previous = before(first), next = after(last);
    const bool smooth_start = (done || closed_) && !corner_[first];
    const bool smooth_end = !corner_[closed_ ? next : last + 1] && (closed_ || last + 1 < count_);
    const bool from_line = smooth_start && line_[previous], to_line = smooth_end && line_[next];
    const bool whole = closed_ && end - done == count_ && !corner_[first];

    Point leaving = from_line ? pieces_[previous].direction
                    : whole   ? unit(run[1] - run[size - 2])
                              : unit(run[std::min(2, size - 1)] - run[0]);
    Point returning = to_line ? pieces_[next].direction * -1.
                      : whole ? leaving * -1.
                              : unit(run[std::max(size - 3, 0)] - run[size - 1]);
    Curves curves;
    fit_smooth(run, leaving, returning, how_.curve_tolerance, curves);
    for (std::size_t j = 0; j < curves.size(); j++) {
      add(curves[j].start, curved_segment(curves[j]), j || from_line || (smooth_start && whole));
    }
    return end;
  }

  const std::vector<Point> &points_;
  f64 spacing_;
  bool closed_;
  const Redraw &how_;
  std::vector<Piece> pieces_;
  int count_;
  Mask line_;                 // per piece
  std::vector<Point> knots_;  // per piece where it starts, and where the last one ends
  Mask corner_;               // the same
  Chain chain_;
};

}  // namespace

std::optional<Outline> propose(const Outline &outline, const std::vector<Point> &nodes,
                               const Proposal &proposal) {
  if (outline.sides.is_frame()) return {};
  const Curves curves = to_curves(outline, nodes);
  if (curves.empty()) return {};
  const std::vector<Point> points = sample(curves);
  const f64 total = total_length(points);
  if (total < SHORTEST_OUTLINE) return {};

  Outline simpler = outline;
  if (const Round::Kind *kind = std::get_if<Round::Kind>(&proposal)) {
    if (!outline.closed) return {};
    std::optional<Round> round = round_like(points, *kind);
    if (!round) return {};
    simpler.shape = *round;
    return simpler;
  }

  const Redraw &how = std::get<Redraw>(proposal);
  if (how.longest && (!outline.closed || total > *how.longest)) return {};
  // Four points for every pixel on short outlines, and down to one on long ones.
  f64 spacing = clamp(total / 64, .25, 1.);
  int count = clamp(static_cast<int>(std::lround(total / spacing)), 4, 20000);
  std::vector<Point> even = space_evenly(points, total, count);
  std::optional<Chain> chain = Redrawer(even, total / count, outline.closed, how).redraw();
  if (!chain) return {};
  simpler.shape = *std::move(chain);
  align_handles(simpler, nodes);
  return simpler;
}
