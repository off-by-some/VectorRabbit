#include "borders.hpp"

#include <utility>

#include "progress.hpp"

namespace {

// What a border costs besides its error: for turning, and for points that are not evenly spread.
constexpr f64 BEND_PRICE = 64, SPREAD_PRICE = 0.6;
// Turns well below this cost next to nothing, and far above it no more than in proportion, so a
// border would rather have one corner than many bends.
constexpr f64 SMALL_TURN = 0.08;

constexpr f64 MOST_MOVED = 2;       // pixels from where a point started
constexpr f64 MOST_STEP = 0.5;      // pixels at once
constexpr f64 USUAL_STEP = 0.35;    // pixels, for all but the few points in a hurry
constexpr f64 USUAL_PART = 0.999;
constexpr int STEPS = 12, IMPROVE_COLORS_EVERY = 5, ESTIMATE_BLUR_EVERY = 10, MOST_TRIES = 6;
constexpr f64 STUCK_STEP = 1e-4;

constexpr f64 CERTAINTY = 1 / (COLOR_NOISE * COLOR_NOISE);

using Points = std::vector<Point>;

f64 dot(const Points &a, const Points &b) {
  f64 sum = 0;
  for (std::size_t i = 0; i < a.size(); i++) sum += a[i].x * b[i].x + a[i].y * b[i].y;
  return sum;
}

// Whether two gradients differ the other way around at this place than they do on the whole. There
// the pixels would push the border away from where it belongs.
bool is_reversed(Sides sides, const Paint &step, Point at, const Slants &slants) {
  f64 agreement = 0;
  for (int c = 0; c < CHANNELS; c++) {
    agreement += step[c] * (step[c] + slants[sides.left].at(at, c) - slants[sides.right].at(at, c));
  }
  return agreement < 0;
}

// The cost of borders through these points, and in `slope` how it changes when each point moves.
f64 measure_cost(const BorderMap &map, Rendering &rendering, const Slants &slants,
                 const Points &points, Points &slope) {
  const std::vector<Edge> &edges = map.mesh.edges;
  f64 cost = 0.5 * rendering.compare(points, edges) / (COLOR_NOISE * COLOR_NOISE);
  rendering.trace_error_back();
  std::fill(slope.begin(), slope.end(), Point{0, 0});

  const std::vector<Rgb> &error = rendering.error();
  const Size size = rendering.size();
  for (const Edge &edge : edges) {
    if (edge.sides.is_frame()) continue;
    const Point a = points[edge.from], b = points[edge.to];
    Paint step;
    for (int c = 0; c < CHANNELS; c++) {
      step[c] = rendering.colors[edge.sides.left][c] - rendering.colors[edge.sides.right][c];
    }
    if (!slants.empty() && is_reversed(edge.sides, step, (a + b) * .5, slants)) continue;
    f64 at_start = 0, at_end = 0;
    each_crossing(a, b, [&](Crossing at) {
      if (!size.contains(at.column, at.row)) return;
      const Rgb &e = error[size.at(at.column, at.row)];
      f64 pull = (e[0] * step[0] + e[1] * step[1] + e[2] * step[2]) * at.part();
      f64 middle = 0.5 * (at.from + at.to);
      at_start += pull * (1 - middle);
      at_end += pull * middle;
    });
    f64 dx = (b.x - a.x) * CERTAINTY, dy = (b.y - a.y) * CERTAINTY;
    slope[edge.from].x -= at_start * dy;
    slope[edge.from].y += at_start * dx;
    slope[edge.to].x -= at_end * dy;
    slope[edge.to].y += at_end * dx;
  }

  for (auto [i, j, k] : map.bends) {
    Point a = points[j] - points[i], b = points[k] - points[j];
    f64 length_a = std::sqrt(::dot(a, a) + 1e-4), length_b = std::sqrt(::dot(b, b) + 1e-4);
    Point u = a * (1 / length_a), v = b * (1 / length_b), turn = v - u;
    f64 bend = std::sqrt(::dot(turn, turn) + SMALL_TURN * SMALL_TURN);
    f64 uneven = length_a - length_b;
    cost += BEND_PRICE * (bend - SMALL_TURN) + SPREAD_PRICE * uneven * uneven;
    Point g = turn * (BEND_PRICE / bend);
    f64 stretch = 2 * SPREAD_PRICE * uneven;
    Point from_a = (g - u * ::dot(g, u)) * (-1 / length_a) + u * stretch;
    Point from_b = (g - v * ::dot(g, v)) * (1 / length_b) - v * stretch;
    slope[i] = slope[i] - from_a;
    slope[j] = slope[j] + from_a - from_b;
    slope[k] = slope[k] + from_b;
  }

  for (std::size_t i = 0; i < slope.size(); i++) {
    slope[i].x *= map.freedom[i].x;
    slope[i].y *= map.freedom[i].y;
  }
  return cost;
}

// Per point, about how far it should move for its slope: little where the colors on both sides
// differ a lot, because there the cost changes fastest.
std::vector<f64> measure_mobility(const BorderMap &map, const std::vector<Paint> &colors) {
  const auto &[points, edges] = map.mesh;
  std::vector<f64> mobility(points.size(), 4 * BEND_PRICE + 4 * SPREAD_PRICE);
  for (const Edge &edge : edges) {
    if (edge.sides.is_frame()) continue;
    f64 stiffness = squared_distance(colors[edge.sides.left], colors[edge.sides.right]);
    stiffness *= 0.5 * length(points[edge.from] - points[edge.to]) / (COLOR_NOISE * COLOR_NOISE);
    mobility[edge.from] += stiffness;
    mobility[edge.to] += stiffness;
  }
  for (f64 &v : mobility) v = 1 / v;
  return mobility;
}

// How far nearly every point moves along x or y. The few that move further are held back anyway.
f64 usual_movement(const Points &direction, std::vector<f32> &scratch) {
  scratch.clear();
  for (Point p : direction) {
    scratch.push_back(std::fabs(p.x));
    scratch.push_back(std::fabs(p.y));
  }
  auto usual = scratch.begin() + static_cast<std::size_t>(USUAL_PART * (scratch.size() - 1));
  std::nth_element(scratch.begin(), usual, scratch.end());
  return *usual;
}

}  // namespace

// Conjugate gradients (Polak-Ribiere), with steps found by the secant method.
void relax_borders(BorderMap &map, Rendering &rendering, const Slants &slants) {
  Points &points = map.mesh.points;
  const Points start = points;
  const std::size_t count = points.size();
  Points slope(count), next_slope(count), downhill(count), next_downhill(count);
  Points direction(count), trial(count);
  std::vector<f32> scratch;
  scratch.reserve(2 * count);

  // Shading comes out of the picture along the borders, and once more when those are nearly right.
  std::vector<Rgb> picture;
  if (!slants.empty()) {
    picture = rendering.wanted;
    remove_shading(picture, map.mesh, slants, rendering);
  }

  rendering.compare(map.mesh);
  for (int i = 0; i < 4; i++) rendering.improve_and_compare(map.mesh);
  rendering.estimate_blur(map.mesh, BlurSearch::Everywhere);

  std::vector<f64> mobility;
  auto apply_mobility = [&](Points &out, const Points &in) {
    for (std::size_t i = 0; i < count; i++) out[i] = in[i] * mobility[i];
  };
  auto go_downhill = [&] {
    for (std::size_t i = 0; i < count; i++) direction[i] = downhill[i] * -1;
  };
  f64 cost, steepness;
  auto restart = [&] {
    mobility = measure_mobility(map, rendering.colors);
    cost = measure_cost(map, rendering, slants, points, slope);
    apply_mobility(downhill, slope);
    go_downhill();
    steepness = dot(slope, downhill);
  };
  restart();

  f64 next_step = 0.5;
  for (int round = 1; round <= STEPS; round++) {
    report(Stage::DrawingCurves, static_cast<f64>(round) / STEPS);
    f64 descent = dot(slope, direction);
    if (descent >= 0) {
      go_downhill();
      descent = -steepness;
    }

    f64 step = std::min(next_step, USUAL_STEP / std::max(usual_movement(direction, scratch), 1e-12));
    f64 better_step = 0, trial_cost = 0;
    bool improved = false;
    for (int attempt = 0; attempt < MOST_TRIES; attempt++) {
      auto moved = [&](f64 from, f64 now, f64 way) {
        f64 to = now + clamp(step * way, -MOST_STEP, MOST_STEP);
        return from + clamp(to - from, -MOST_MOVED, MOST_MOVED);
      };
      for (std::size_t i = 0; i < count; i++) {
        trial[i] = {moved(start[i].x, points[i].x, direction[i].x),
                    moved(start[i].y, points[i].y, direction[i].y)};
      }
      trial_cost = measure_cost(map, rendering, slants, trial, next_slope);
      f64 descent_there = dot(next_slope, direction);
      better_step =
          descent_there > descent ? step * descent / (descent - descent_there) : 2 * step;
      if (trial_cost <= cost) {
        improved = true;
        break;
      }
      step = clamp(better_step, 0.1 * step, 0.5 * step);
    }
    if (!improved) {
      go_downhill();
      next_step = step;
      if (step < STUCK_STEP) break;
      continue;
    }
    next_step = clamp(better_step, 0.25 * step, 3 * step);
    std::swap(points, trial);
    cost = trial_cost;

    if (round % IMPROVE_COLORS_EVERY == 0) {
      rendering.improve_colors(map.mesh);
      if (!slants.empty()) remove_shading(picture, map.mesh, slants, rendering);
      if (round % ESTIMATE_BLUR_EVERY == 0) {
        rendering.estimate_blur(map.mesh, BlurSearch::Nearby);
      }
      restart();
      continue;
    }
    apply_mobility(next_downhill, next_slope);
    f64 keep = std::max(
        0., (dot(next_slope, next_downhill) - dot(slope, next_downhill)) / steepness);
    std::swap(slope, next_slope);
    std::swap(downhill, next_downhill);
    steepness = dot(slope, downhill);
    for (std::size_t i = 0; i < count; i++) direction[i] = direction[i] * keep - downhill[i];
  }
  if (!slants.empty()) rendering.wanted = std::move(picture);
}
