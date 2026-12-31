#include "joins.hpp"

#include <algorithm>

#include "fitting.hpp"

namespace {

constexpr f64 MOST_OFF = .5;          // pixels
constexpr std::size_t MOST_JOINED = 6;
constexpr f64 SHARP_TURN = .6;        // radians: from here on a corner is meant
constexpr f64 WHOLE = 1e9;            // a tolerance that never splits a curve

std::vector<Point> sample(const Curves &curves, std::size_t first, std::size_t count) {
  std::vector<Point> points{curves[first].start};
  for (std::size_t j = 0; j < count; j++) {
    const Bezier &curve = curves[(first + j) % curves.size()];
    int steps = clamp(static_cast<int>(length(curve.end - curve.start) * 2), 4, 64);
    for (int i = 1; i <= steps; i++) points.push_back(curve.at(static_cast<f64>(i) / steps));
  }
  return points;
}

// The direction in which a border sets out, from how it goes on: whatever happens right at its end
// says more about the pixels there than about the border.
Point direction_at_start(const std::vector<Point> &points, bool from_end) {
  const std::size_t last = points.size() - 1;
  auto at = [&](std::size_t i) { return points[from_end ? last - i : i]; };
  std::vector<f64> passed(last + 1);
  for (std::size_t i = 1; i <= last; i++) passed[i] = passed[i - 1] + length(at(i) - at(i - 1));
  auto after = [&](f64 part) {
    std::size_t i = 0;
    while (i < last && passed[i] < part * passed[last]) i++;
    return at(i);
  };
  Point quarter = after(.25), half = after(.5);
  Point one = unit(quarter - at(0)), two = unit(half - quarter);
  return unit(one + (one - two) * .5);
}

f64 distance_to(Point p, Point a, Point b) {
  Point along = b - a;
  f64 t = clamp(dot(p - a, along) / std::max(dot(along, along), 1e-12), 0., 1.);
  return length(p - (a + along * t));
}

f64 most_off(const std::vector<Point> &points, const Bezier &curve) {
  constexpr int STEPS = 24;
  Point drawn[STEPS + 1];
  for (int i = 0; i <= STEPS; i++) drawn[i] = curve.at(static_cast<f64>(i) / STEPS);
  f64 most = 0;
  for (Point p : points) {
    f64 least = 1e9;
    for (int i = 0; i < STEPS; i++) least = std::min(least, distance_to(p, drawn[i], drawn[i + 1]));
    most = std::max(most, least);
  }
  return most;
}

// Which ends of a flowing curve are smooth.
struct Flow {
  bool start = false, end = false;
};

Bezier one_curve(const Outline &outline, const Curves &curves, std::size_t first,
                 std::size_t count, const std::vector<Point> &points, Flow *flow = nullptr) {
  const std::vector<Segment> &segments = std::get<Chain>(outline.shape).segments;
  const std::size_t size = segments.size(), last = (first + count - 1) % size;
  auto way = [](Point from, Point to) { return unit(to - from); };
  const Bezier &a = curves[first], &b = curves[last];
  Point leaving = outline.is_smooth(first) && !segments[first].is_line()
                      ? way(a.start, a.start_handle)
                      : direction_at_start(points, false);
  Point returning = outline.is_smooth(first + count) && !segments[last].is_line()
                        ? way(b.end, b.end_handle)
                        : direction_at_start(points, true);
  if (flow) {
    auto nearly = [](Point one, Point other) {
      return std::fabs(wrap(angle_of(one) - angle_of(other))) < SHARP_TURN;
    };
    const std::size_t before = (first + size - 1) % size, after = (last + 1) % size;
    if (!outline.is_node(first)) {
      Point in = segments[before].is_line() ? way(curves[before].start, curves[before].end)
                                            : way(curves[before].end_handle, curves[before].end);
      flow->start = nearly(in, leaving);
      if (flow->start) leaving = in;
    }
    if (!outline.is_node(first + count)) {
      Point out = segments[after].is_line() ? way(curves[after].start, curves[after].end)
                                            : way(curves[after].start, curves[after].start_handle);
      flow->end = nearly(out, returning * -1.);
      if (flow->end) returning = out * -1.;
    }
  }
  Curves fitted;
  fit_smooth(points, leaving, returning, WHOLE, fitted);
  return fitted[0];
}

}  // namespace

std::vector<Join> find_joins(const Outline &outline, const std::vector<Point> &nodes) {
  const Chain *chain = std::get_if<Chain>(&outline.shape);
  std::vector<Join> joins;
  if (!chain || outline.sides.is_frame()) return joins;
  const std::size_t size = chain->segments.size(), fewest = outline.closed ? 2 : 1;
  const Curves curves = to_curves(outline, nodes);

  for (std::size_t first = 0; first < size; first++) {
    for (std::size_t count = 2; count <= MOST_JOINED && size - count + 1 >= fewest; count++) {
      if (!outline.closed && first + count > size) break;
      const std::vector<Point> points = sample(curves, first, count);
      const Bezier line = Bezier::line(points.front(), points.back());
      f64 off = most_off(points, line);
      if (off < MOST_OFF && (!outline.closed || size - count + 1 > 2)) {
        joins.push_back({Join::Into::Line, first, count, off});
      }
      off = most_off(points, one_curve(outline, curves, first, count, points));
      if (off < MOST_OFF) joins.push_back({Join::Into::Curve, first, count, off});
      if (size - count < 1) continue;
      Flow flow;
      off = most_off(points, one_curve(outline, curves, first, count, points, &flow));
      if (off < MOST_OFF && (flow.start || flow.end)) {
        joins.push_back({Join::Into::FlowingCurve, first, count, off});
      }
    }
    if ((first || outline.closed) && !chain->smooth[first]) {
      const std::size_t before = (first + size - 1) % size;
      if (chain->segments[before].is_line() && chain->segments[first].is_line()) continue;
      const Bezier &a = curves[before], &b = curves[first];
      Point in = a.end - (chain->segments[before].is_line() ? a.start : a.end_handle);
      Point out = (chain->segments[first].is_line() ? b.end : b.start_handle) - b.start;
      f64 turn = std::fabs(wrap(angle_of(out) - angle_of(in)));
      if (turn < SHARP_TURN) {
        f64 off = turn * std::min(length(in), length(out));
        joins.push_back({Join::Into::SmoothKnot, first, 0, off});
      }
    }
  }
  // The most segments for the least movement.
  auto worth = [](const Join &join) {
    return std::max<std::size_t>(join.count, 1) / (join.off + .05);
  };
  std::stable_sort(joins.begin(), joins.end(),
                   [&](const Join &a, const Join &b) { return worth(a) > worth(b); });
  return joins;
}

Joined apply_joins(const Outline &outline, const std::vector<Point> &nodes,
                   const std::vector<Join> &joins) {
  const Chain &chain = std::get<Chain>(outline.shape);
  const std::size_t size = chain.segments.size();
  const Curves curves = to_curves(outline, nodes);
  constexpr int NONE = -1, INSIDE = -2;
  std::vector<int> join_at(size, NONE);
  for (std::size_t j = 0; j < joins.size(); j++) {
    if (joins[j].into == Join::Into::SmoothKnot) continue;
    for (std::size_t i = 0; i < joins[j].count; i++) {
      join_at[(joins[j].first + i) % size] = i ? INSIDE : static_cast<int>(j);
    }
  }

  Joined joined{outline, {}, std::vector<std::size_t>(joins.size())};
  Chain &simpler = std::get<Chain>(joined.outline.shape);
  simpler = {};
  std::vector<std::size_t> new_place(size), smooth_at;
  for (std::size_t i = 0; i < size; i++) {
    if (join_at[i] == INSIDE) continue;
    new_place[i] = simpler.segments.size();
    simpler.knots.push_back(chain.knots[i]);
    simpler.smooth.push_back(chain.smooth[i]);
    joined.kept.push_back(i);
    if (join_at[i] == NONE) {
      simpler.segments.push_back(chain.segments[i]);
      continue;
    }
    const Join &join = joins[join_at[i]];
    joined.where[join_at[i]] = simpler.segments.size();
    if (join.into == Join::Into::Line) {
      simpler.segments.push_back({});
      continue;
    }
    const bool flowing = join.into == Join::Into::FlowingCurve;
    Flow flow;
    const std::vector<Point> points = sample(curves, join.first, join.count);
    simpler.segments.push_back(curved_segment(one_curve(
        outline, curves, join.first, join.count, points, flowing ? &flow : nullptr)));
    if (flow.start) smooth_at.push_back(join.first);
    if (flow.end) smooth_at.push_back(join.first + join.count);
  }
  const std::size_t now = simpler.segments.size();
  for (std::size_t knot : smooth_at) simpler.smooth[new_place[knot % size]] = 1;
  for (std::size_t j = 0; j < joins.size(); j++) {
    if (joins[j].into != Join::Into::SmoothKnot) continue;
    const std::size_t knot = joined.where[j] = new_place[joins[j].first];
    simpler.smooth[knot] = 1;
    Segment &before = simpler.segments[(knot + now - 1) % now], &after = simpler.segments[knot];
    if (before.is_line() || after.is_line()) continue;
    f64 turn = wrap(after.handles->start.angle - before.handles->end.angle);
    before.handles->end.angle += turn / 2;
  }
  // Nothing can be smooth between two lines.
  for (std::size_t i = 0; i < now; i++) {
    if (simpler.segments[(i + now - 1) % now].is_line() && simpler.segments[i].is_line()) {
      simpler.smooth[i] = 0;
    }
  }
  align_handles(joined.outline, nodes);
  return joined;
}
