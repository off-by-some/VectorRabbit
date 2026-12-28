#include "network.hpp"

namespace {

constexpr f64 SMOOTH_TURN = .05;  // curves that meet at a smaller angle are meant to be smooth

constexpr f64 BIG_ROUND = 60;     // from this size, four curves are visibly not an ellipse
constexpr f64 EDGE_LENGTH = 1.2;  // of the drawing, in pixels
constexpr int FEWEST_CURVE_EDGES = 5, FEWEST_ROUND_EDGES = 12, MOST_EDGES = 4000;

f64 angle_or(Point handle, f64 otherwise) {
  return dot(handle, handle) > 1e-12 ? angle_of(handle) : otherwise;
}

bool has_handles(const Bezier &curve) {
  Point a = curve.start_handle - curve.start, b = curve.end - curve.end_handle;
  return dot(a, a) + dot(b, b) >= 1e-12;
}

Bezier to_bezier(const Segment &segment, Point from, Point to) {
  if (segment.is_line()) return Bezier::line(from, to);
  const auto &[start, end] = *segment.handles;
  return {from, from + polar(start.angle) * start.length, to - polar(end.angle) * end.length, to};
}

Curves round_to_curves(const Round &round) {
  const int count = round.widest() > BIG_ROUND ? 8 : 4;
  const f64 handle = 4. / 3 * std::tan(M_PI / 2 / count);
  const f64 c = std::cos(round.tilt), s = std::sin(round.tilt);
  auto speed = [&](f64 turn) {
    f64 x = -round.width * std::sin(turn), y = round.height * std::cos(turn);
    return Point{c * x - s * y, s * x + c * y};
  };
  Curves curves;
  for (int i = 0; i < count; i++) {
    f64 from = 2 * M_PI * i / count, to = 2 * M_PI * (i + 1) / count;
    Point a = round.at(from), b = round.at(i + 1 == count ? 0 : to);  // exactly where it started
    curves.push_back({a, a + speed(from) * handle, b - speed(to) * handle, b});
  }
  return curves;
}

}  // namespace

Point Round::at(f64 turn) const {
  f64 c = std::cos(tilt), s = std::sin(tilt);
  f64 x = width * std::cos(turn), y = height * std::sin(turn);
  return {center.x + c * x - s * y, center.y + s * x + c * y};
}

Segment curved_segment(const Bezier &curve) {
  Point start = curve.start_handle - curve.start, end = curve.end - curve.end_handle;
  f64 straight = angle_of(curve.end - curve.start);
  return {Segment::Handles{{angle_or(start, straight), std::max(length(start), 1e-3)},
                           {angle_or(end, straight), std::max(length(end), 1e-3)}}};
}

Point Outline::knot(std::size_t i, const std::vector<Point> &nodes) const {
  const Chain &chain = std::get<Chain>(shape);
  const std::size_t count = chain.segments.size();
  if (closed) return chain.knots[i % count];
  if (i == 0) return nodes[first_node];
  return i == count ? nodes[last_node] : chain.knots[i];
}

bool Outline::is_smooth(std::size_t knot) const {
  const Chain &chain = std::get<Chain>(shape);
  if (closed) return chain.smooth[knot % chain.segments.size()];
  return !is_node(knot) && chain.smooth[knot];
}

void align_handles(Outline &outline, const std::vector<Point> &nodes) {
  Chain *chain = std::get_if<Chain>(&outline.shape);
  if (!chain) return;
  const std::size_t count = chain->segments.size();
  auto direction = [&](std::size_t line) {
    return angle_of(outline.knot(line + 1, nodes) - outline.knot(line, nodes));
  };
  for (std::size_t i = 0; i < count; i++) {
    if (chain->segments[i].is_line()) continue;
    auto &[start, end] = *chain->segments[i].handles;
    if (outline.is_smooth(i)) {
      std::size_t before = (i + count - 1) % count;
      const Segment &other = chain->segments[before];
      start.angle = other.is_line() ? direction(before) : other.handles->end.angle;
    }
    if (outline.is_smooth(i + 1)) {
      std::size_t after = (i + 1) % count;
      if (chain->segments[after].is_line()) end.angle = direction(after);
    }
  }
}

Chain to_chain(const Curves &curves, bool closed) {
  const std::size_t count = curves.size();
  Chain chain;
  chain.smooth.assign(count, 0);
  for (const Bezier &curve : curves) {
    chain.knots.push_back(curve.start);
    chain.segments.push_back(has_handles(curve) ? curved_segment(curve) : Segment{});
  }
  for (std::size_t i = closed ? 0 : 1; i < count; i++) {
    const Segment &before = chain.segments[(i + count - 1) % count], &after = chain.segments[i];
    if (before.is_line() || after.is_line()) continue;
    f64 turn = wrap(after.handles->start.angle - before.handles->end.angle);
    chain.smooth[i] = std::fabs(turn) < SMOOTH_TURN;
  }
  return chain;
}

Curves to_curves(const Outline &outline, const std::vector<Point> &nodes) {
  if (const Round *round = std::get_if<Round>(&outline.shape)) return round_to_curves(*round);
  const std::vector<Segment> &segments = std::get<Chain>(outline.shape).segments;
  Curves curves;
  for (std::size_t i = 0; i < segments.size(); i++) {
    curves.push_back(to_bezier(segments[i], outline.knot(i, nodes), outline.knot(i + 1, nodes)));
  }
  return curves;
}

int count_parameters(const Outline &outline) {
  if (const Round *round = std::get_if<Round>(&outline.shape)) {
    return round->kind == Round::Kind::Circle ? 3 : 5;
  }
  const std::vector<Segment> &segments = std::get<Chain>(outline.shape).segments;
  const std::size_t count = segments.size();
  int parameters = 2 * static_cast<int>(outline.closed ? count : count - 1);  // knots
  for (std::size_t i = 0; i < count; i++) {
    if (segments[i].is_line()) continue;
    // Two lengths, and the angles that do not follow from another segment. The angle of a smooth
    // knot between two curves is counted once, with the curve before it.
    bool follows_line = outline.is_smooth(i + 1) && segments[(i + 1) % count].is_line();
    parameters += 2 + !outline.is_smooth(i) + !follows_line;
  }
  return parameters;
}

Drawing draw(const std::vector<Outline> &outlines, const std::vector<Point> &nodes) {
  Drawing drawing;
  auto &[points, edges] = drawing.mesh;
  for (std::size_t q = 0; q < outlines.size(); q++) {
    const Outline &outline = outlines[q];
    drawing.first.push_back(edges.size());
    auto line_to = [&](Point p, std::size_t segment, f64 at) {
      points.push_back(p);
      i32 last = static_cast<i32>(points.size()) - 1;
      edges.push_back({last - 1, last, outline.sides});
      drawing.places.push_back({static_cast<i32>(q), static_cast<i32>(segment), at});
    };

    if (const Round *round = std::get_if<Round>(&outline.shape)) {
      // Edges as long as they can be without cutting off a visible part of the curve.
      f64 edge_length = std::min(1.5, std::sqrt(.06 * round->widest()));
      int count = clamp(static_cast<int>(std::ceil(2 * M_PI * round->widest() / edge_length)),
                        FEWEST_ROUND_EDGES, MOST_EDGES);
      const Point start = round->at(0);
      points.push_back(start);
      for (int i = 1; i <= count; i++) {
        line_to(i == count ? start : round->at(2 * M_PI * i / count), 0,
                2 * M_PI * (i - .5) / count);
      }
      continue;
    }

    const std::vector<Segment> &segments = std::get<Chain>(outline.shape).segments;
    points.push_back(outline.knot(0, nodes));
    for (std::size_t s = 0; s < segments.size(); s++) {
      const Point from = outline.knot(s, nodes), to = outline.knot(s + 1, nodes);
      const Segment &segment = segments[s];
      const Bezier curve = to_bezier(segment, from, to);
      f64 distance = length(to - from);
      if (!segment.is_line()) {
        const auto &[start, end] = *segment.handles;
        distance = std::max(distance, (distance + start.length + end.length) * .9);
      }
      int count = 1;
      if (!outline.sides.is_frame()) {
        count = std::max(static_cast<int>(std::ceil(distance / EDGE_LENGTH)),
                         segment.is_line() ? 1 : FEWEST_CURVE_EDGES);
      }
      count = std::min(count, MOST_EDGES);
      for (int j = 1; j <= count; j++) {
        f64 t = static_cast<f64>(j) / count;
        Point p = j == count          ? to
                  : segment.is_line() ? from * (1 - t) + to * t
                                      : curve.at(t);
        line_to(p, s, t - .5 / count);
      }
    }
  }
  drawing.first.push_back(edges.size());
  return drawing;
}
