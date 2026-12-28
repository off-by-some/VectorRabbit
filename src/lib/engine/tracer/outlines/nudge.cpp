#include "nudge.hpp"

namespace {

// Squared color difference, over all channels, below which nobody sees an edge: it tells nothing.
constexpr f64 INVISIBLE_EDGE = 27;

// The most that anything moves in one step.
constexpr f64 MOST_MOVED = .7, MOST_TURNED = .3, MOST_TILTED = .2;  // pixels, and radians
constexpr f64 MOST_LONGER = .3;  // for a handle, as a part of the length of its segment
constexpr f64 SHORTEST_HANDLE = .02, LONGEST_HANDLE = 1.5;  // the same
constexpr f64 SMALLEST_ROUND = .2;                          // pixels

// Every number that can change has a column. Nodes come first, then the outlines in order.
constexpr i32 PER_POINT = 2;    // x, y
constexpr i32 PER_ROUND = 5;    // center x, y, width, height, tilt
constexpr i32 PER_SEGMENT = 4;  // angle and length of the handle at the start, then at the end
enum RoundColumn : i32 { CENTER = 0, WIDTH = 2, HEIGHT = 3, TILT = 4 };
enum SegmentColumn : i32 { START_ANGLE, START_LENGTH, END_ANGLE, END_LENGTH };

class Columns {
 public:
  explicit Columns(const Network &network) : network_(network) {
    count_ = PER_POINT * static_cast<i32>(network.nodes.size());
    for (const Outline &outline : network.outlines) {
      first_.push_back(count_);
      if (std::holds_alternative<Round>(outline.shape)) {
        count_ += PER_ROUND;
      } else if (!outline.sides.is_frame()) {
        count_ += (PER_POINT + PER_SEGMENT) * segments(outline);
      }
    }
  }

  i32 count() const { return count_; }
  i32 node(i32 node) const { return PER_POINT * node; }
  i32 round(std::size_t outline, RoundColumn what) const { return first_[outline] + what; }
  i32 knot(std::size_t outline, std::size_t knot) const {
    return first_[outline] + PER_POINT * static_cast<i32>(knot);
  }
  i32 segment(std::size_t outline, std::size_t segment, SegmentColumn what) const {
    i32 knots = PER_POINT * segments(network_.outlines[outline]);
    return first_[outline] + knots + PER_SEGMENT * static_cast<i32>(segment) + what;
  }

 private:
  static i32 segments(const Outline &outline) {
    return static_cast<i32>(std::get<Chain>(outline.shape).segments.size());
  }

  const Network &network_;
  std::vector<i32> first_;  // per outline
  i32 count_;
};

// One edge of the drawing: how far it wants to move sideways, and how much each number moves it.
struct Row {
  // Two knots, two lengths, and two angles that can each depend on two other knots.
  static constexpr int MOST = 14;
  i32 column[MOST];
  f32 effect[MOST];
  int count = 0;
  f32 wanted, weight;

  void add(i32 at, f64 value) {
    column[count] = at;
    effect[count++] = value;
  }
};

class RowBuilder {
 public:
  RowBuilder(const Network &network, const Columns &columns)
      : network_(network), columns_(columns) {}

  // How the numbers of its outline move this place in direction `normal`.
  void add_effects(Row &row, Place place, Point normal) const {
    const Outline &outline = network_.outlines[place.outline];
    if (const Round *round = std::get_if<Round>(&outline.shape)) {
      add_round(row, place, *round, normal);
    } else {
      add_segment(row, place, outline, normal);
    }
  }

 private:
  void add_round(Row &row, Place place, const Round &round, Point normal) const {
    const f64 c = std::cos(round.tilt), s = std::sin(round.tilt);
    const f64 cu = std::cos(place.at), su = std::sin(place.at);
    auto column = [&](RoundColumn what) { return columns_.round(place.outline, what); };
    row.add(column(CENTER), normal.x);
    row.add(column(CENTER) + 1, normal.y);
    f64 wider = (c * normal.x + s * normal.y) * cu, higher = (-s * normal.x + c * normal.y) * su;
    if (round.kind == Round::Kind::Circle) {
      row.add(column(WIDTH), wider + higher * (round.height < 0 ? -1 : 1));
      return;
    }
    row.add(column(WIDTH), wider);
    row.add(column(HEIGHT), higher);
    f64 x = round.width * cu, y = round.height * su;
    row.add(column(TILT), normal.x * (-s * x - c * y) + normal.y * (c * x - s * y));
  }

  void add_segment(Row &row, Place place, const Outline &outline, Point normal) const {
    const Chain &chain = std::get<Chain>(outline.shape);
    const std::size_t i = place.segment, count = chain.segments.size();
    const Segment &segment = chain.segments[i];
    const f64 t = place.at, u = 1 - t;
    if (segment.is_line()) {
      add_knot(row, place, outline, i, u, normal);
      add_knot(row, place, outline, i + 1, t, normal);
      return;
    }
    const f64 b0 = u * u * u, b1 = 3 * t * u * u, b2 = 3 * t * t * u, b3 = t * t * t;
    add_knot(row, place, outline, i, b0 + b1, normal);
    add_knot(row, place, outline, i + 1, b2 + b3, normal);

    const auto &[start, end] = *segment.handles;
    const Point start_way = polar(start.angle), end_way = polar(end.angle);
    auto column = [&](std::size_t of, SegmentColumn what) {
      return columns_.segment(place.outline, of, what);
    };
    row.add(column(i, START_LENGTH), b1 * dot(start_way, normal));
    row.add(column(i, END_LENGTH), -b2 * dot(end_way, normal));

    // An angle is that of a neighboring line, shared with the curve before, or its own.
    const f64 start_turn = b1 * start.length * dot(across(start_way), normal);
    const f64 end_turn = -b2 * end.length * dot(across(end_way), normal);
    const std::size_t before = (i + count - 1) % count, after = (i + 1) % count;
    if (!outline.is_smooth(i)) {
      row.add(column(i, START_ANGLE), start_turn);
    } else if (chain.segments[before].is_line()) {
      add_line_angle(row, place, outline, before, start_turn);
    } else {
      row.add(column(before, END_ANGLE), start_turn);
    }
    if (outline.is_smooth(i + 1) && chain.segments[after].is_line()) {
      add_line_angle(row, place, outline, after, end_turn);
    } else {
      row.add(column(i, END_ANGLE), end_turn);
    }
  }

  void add_knot(Row &row, Place place, const Outline &outline, std::size_t knot, f64 share,
                Point normal) const {
    i32 column;
    Freedom freedom = {1, 1};
    if (outline.is_node(knot)) {
      i32 node = knot ? outline.last_node : outline.first_node;
      column = columns_.node(node);
      freedom = network_.node_freedom[node];
    } else {
      const std::size_t count = std::get<Chain>(outline.shape).segments.size();
      column = columns_.knot(place.outline, outline.closed ? knot % count : knot);
    }
    if (freedom.x) row.add(column, share * normal.x);
    if (freedom.y) row.add(column + 1, share * normal.y);
  }

  // Turning a line means moving the knots at its ends. Nodes stay out of this: other outlines
  // depend on them.
  void add_line_angle(Row &row, Place place, const Outline &outline, std::size_t line,
                      f64 effect) const {
    const Point along = outline.knot(line + 1, network_.nodes) - outline.knot(line, network_.nodes);
    const f64 squared = std::max(dot(along, along), 1e-6);
    const f64 x = -along.y / squared * effect, y = along.x / squared * effect;
    const std::size_t count = std::get<Chain>(outline.shape).segments.size();
    for (std::size_t end = 0; end < 2; end++) {
      if (outline.is_node(line + end)) continue;
      std::size_t knot = outline.closed ? (line + end) % count : line + end;
      i32 column = columns_.knot(place.outline, knot);
      f64 sign = end ? 1 : -1;
      row.add(column, sign * x);
      row.add(column + 1, sign * y);
    }
  }

  const Network &network_;
  const Columns &columns_;
};

// The error under an edge says how far it is from where the pixels want it.
std::vector<Row> build_rows(const Network &network,
                            const Columns &columns, const Drawing &drawing,
                            const Rendering &rendering, const Slants &slants, const Mask *only) {
  const RowBuilder builder(network, columns);
  const auto &[points, edges] = drawing.mesh;
  const std::vector<Rgb> &error = rendering.error();
  const Size size = rendering.size();
  auto color_at = [&](i32 region, Point at, int c) {
    f64 color = rendering.colors[region][c];
    return slants.empty() ? color : color + slants[region].at(at, c);
  };

  std::vector<Row> rows;
  rows.reserve(edges.size());
  for (std::size_t q = 0; q < edges.size(); q++) {
    const Edge &edge = edges[q];
    const Place place = drawing.places[q];
    if (edge.sides.is_frame() || (only && !(*only)[place.outline])) continue;
    const Point a = points[edge.from], b = points[edge.to];
    const f64 distance = length(b - a);
    if (distance < 1e-6) continue;
    const Point middle = (a + b) * .5;
    const Point normal = {-(b.y - a.y) / distance, (b.x - a.x) / distance};

    Paint step;
    f64 contrast = 0;
    for (int c = 0; c < CHANNELS; c++) {
      step[c] = color_at(edge.sides.left, middle, c) - color_at(edge.sides.right, middle, c);
      contrast += step[c] * step[c];
    }
    if (contrast < INVISIBLE_EDGE) continue;
    f64 pull = 0;
    each_crossing(a, b, [&](Crossing at) {
      if (!size.contains(at.column, at.row)) return;
      const Rgb &e = error[size.at(at.column, at.row)];
      pull += (e[0] * step[0] + e[1] * step[1] + e[2] * step[2]) * at.part();
    });

    Row row;
    row.weight = contrast * distance;
    row.wanted = clamp(-pull / contrast, -1., 1.);
    builder.add_effects(row, place, normal);
    rows.push_back(row);
  }
  return rows;
}

// Least squares, by conjugate gradients on the normal equations. Every column is scaled to unit
// length, and slightly damped, so that numbers the pixels say nothing about stay as they are.
std::vector<f64> solve(std::vector<Row> rows, i32 columns, int most_rounds) {
  constexpr f64 DAMPING = 1e-3, GOOD_ENOUGH = 1e-5, NO_EFFECT = 1e-3;
  std::vector<f64> scale(columns), solution(columns), rest(columns), change(columns);
  for (const Row &row : rows) {
    for (int i = 0; i < row.count; i++) {
      scale[row.column[i]] += row.weight * row.effect[i] * row.effect[i];
    }
  }
  for (f64 &v : scale) v = v > NO_EFFECT ? 1 / std::sqrt(v) : 0;
  for (Row &row : rows) {
    for (int i = 0; i < row.count; i++) {
      row.effect[i] *= scale[row.column[i]];
      rest[row.column[i]] += row.weight * row.effect[i] * row.wanted;
    }
  }

  std::vector<f64> direction = rest;
  f64 left = 0;
  for (f64 v : rest) left += v * v;
  const f64 at_first = left;
  for (int round = 0; round < most_rounds && left > GOOD_ENOUGH * at_first && left > 0; round++) {
    std::fill(change.begin(), change.end(), 0);
    for (const Row &row : rows) {
      f64 sum = 0;
      for (int i = 0; i < row.count; i++) sum += row.effect[i] * direction[row.column[i]];
      sum *= row.weight;
      for (int i = 0; i < row.count; i++) change[row.column[i]] += row.effect[i] * sum;
    }
    f64 curvature = 0;
    for (i32 i = 0; i < columns; i++) {
      change[i] += DAMPING * direction[i];
      curvature += direction[i] * change[i];
    }
    f64 step = left / curvature, now_left = 0;
    for (i32 i = 0; i < columns; i++) {
      solution[i] += step * direction[i];
      rest[i] -= step * change[i];
      now_left += rest[i] * rest[i];
    }
    f64 keep = now_left / left;
    left = now_left;
    for (i32 i = 0; i < columns; i++) direction[i] = rest[i] + keep * direction[i];
  }
  for (i32 i = 0; i < columns; i++) solution[i] *= scale[i];
  return solution;
}

void apply(const std::vector<f64> &solution, const Columns &columns, Size size, Network &network) {
  auto limited = [&](i32 column, f64 most) { return clamp(solution[column], -most, most); };
  auto move = [&](Point &p, i32 column) {
    f64 distance = std::hypot(solution[column], solution[column + 1]);
    f64 part = distance > MOST_MOVED ? MOST_MOVED / distance : 1;
    p.x += solution[column] * part;
    p.y += solution[column + 1] * part;
  };

  for (std::size_t i = 0; i < network.nodes.size(); i++) {
    Point &node = network.nodes[i];
    move(node, columns.node(static_cast<i32>(i)));
    node.x = clamp(node.x, 0., static_cast<f64>(size.width));
    node.y = clamp(node.y, 0., static_cast<f64>(size.height));
  }

  for (std::size_t q = 0; q < network.outlines.size(); q++) {
    Outline &outline = network.outlines[q];
    if (outline.sides.is_frame()) continue;
    if (Round *round = std::get_if<Round>(&outline.shape)) {
      move(round->center, columns.round(q, CENTER));
      const f64 way = round->height < 0 ? -1 : 1;
      f64 wider = limited(columns.round(q, WIDTH), MOST_MOVED);
      round->width = std::max(round->width + wider, SMALLEST_ROUND);
      if (round->kind == Round::Kind::Circle) {
        round->height = way * round->width;
      } else {
        f64 height = round->height + limited(columns.round(q, HEIGHT), MOST_MOVED);
        round->height = way * std::max(way * height, SMALLEST_ROUND);
        round->tilt += limited(columns.round(q, TILT), MOST_TILTED);
      }
      continue;
    }

    Chain &chain = std::get<Chain>(outline.shape);
    for (std::size_t knot = outline.closed ? 0 : 1; knot < chain.knots.size(); knot++) {
      move(chain.knots[knot], columns.knot(q, knot));
    }
    for (std::size_t i = 0; i < chain.segments.size(); i++) {
      if (chain.segments[i].is_line()) continue;
      const Point along = outline.knot(i + 1, network.nodes) - outline.knot(i, network.nodes);
      const f64 distance = std::max(length(along), .05);
      auto change = [&](Handle &handle, SegmentColumn angle, SegmentColumn length) {
        handle.angle += limited(columns.segment(q, i, angle), MOST_TURNED);
        f64 longer = limited(columns.segment(q, i, length), MOST_LONGER * distance);
        handle.length =
            clamp(handle.length + longer, SHORTEST_HANDLE * distance, LONGEST_HANDLE * distance);
      };
      change(chain.segments[i].handles->start, START_ANGLE, START_LENGTH);
      change(chain.segments[i].handles->end, END_ANGLE, END_LENGTH);
    }
    align_handles(outline, network.nodes);
  }
}

}  // namespace

// A Gauss-Newton step. With only some of the outlines it is for a trial, which needs less precision.
void nudge(Network &network, const Drawing &drawing,
           const Rendering &rendering, const Slants &slants, const Mask *only) {
  const Columns columns(network);
  std::vector<Row> rows =
      build_rows(network, columns, drawing, rendering, slants, only);
  std::vector<f64> solution = solve(std::move(rows), columns.count(), only ? 12 : 25);
  apply(solution, columns, rendering.size(), network);
}
