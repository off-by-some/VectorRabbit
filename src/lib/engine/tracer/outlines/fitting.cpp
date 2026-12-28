#include "fitting.hpp"

namespace {

constexpr int FIT_ROUNDS = 6;
// The length of a handle, as a part of the length of the curve. Others make loops or kinks.
constexpr f64 SHORTEST_HANDLE = 0.02, LONGEST_HANDLE = 1.2;

constexpr f64 CORNER = 52 * M_PI / 180;  // a turn sharper than this
constexpr f64 CORNER_REACH = 3.5;        // pixels to either side over which it is measured

struct Fit {
  Bezier curve;
  f64 error;  // the largest distance to a point
  int worst;  // the point that has it
};

// One curve by least squares (Schneider), moving each point's place on the curve as it improves.
Fit fit_one(std::span<const Point> points, Point leaving, Point returning) {
  const int count = static_cast<int>(points.size());
  const Point first = points.front(), last = points.back();
  std::vector<f64> place(count);
  for (int i = 1; i < count; i++) {
    Point step = points[i] - points[i - 1];
    place[i] = place[i - 1] + std::sqrt(dot(step, step));
  }
  const f64 length = place.back();
  if (count == 2 || length < 1e-9) {
    f64 third = std::sqrt(dot(last - first, last - first)) / 3;
    return {{first, first + leaving * third, last + returning * third, last}, 0, count / 2};
  }
  for (f64 &t : place) t /= length;

  Fit fit{};
  f64 squared_error = 0;
  for (int round = 0; round < FIT_ROUNDS; round++) {
    f64 a11 = 0, a12 = 0, a22 = 0, b1 = 0, b2 = 0, between = dot(leaving, returning);
    for (int i = 0; i < count; i++) {
      f64 t = place[i], u = 1 - t, w1 = 3 * t * u * u, w2 = 3 * t * t * u;
      Point rest = points[i] - (first * (u * u * u + w1) + last * (t * t * t + w2));
      a11 += w1 * w1;
      a22 += w2 * w2;
      a12 += w1 * w2 * between;
      b1 += w1 * dot(rest, leaving);
      b2 += w2 * dot(rest, returning);
    }
    f64 determinant = a11 * a22 - a12 * a12, a = 0, b = 0;
    if (std::fabs(determinant) > 1e-12 * a11 * a22) {
      a = (b1 * a22 - b2 * a12) / determinant;
      b = (b2 * a11 - b1 * a12) / determinant;
    }
    auto usable = [&](f64 handle) {
      return handle > SHORTEST_HANDLE * length && handle < LONGEST_HANDLE * length;
    };
    if (!usable(a) || !usable(b)) a = b = length / 3;
    fit.curve = {first, first + leaving * a, last + returning * b, last};

    squared_error = 0;
    fit.worst = count / 2;
    const auto &[p0, p1, p2, p3] = fit.curve;
    for (int i = 1; i < count - 1; i++) {
      f64 t = place[i], u = 1 - t;
      Point rest = fit.curve.at(t) - points[i];
      Point speed = ((p1 - p0) * (u * u) + (p2 - p1) * (2 * t * u) + (p3 - p2) * (t * t)) * 3.;
      Point bend = ((p2 - p1 * 2. + p0) * u + (p3 - p2 * 2. + p1) * t) * 6.;
      f64 squared = dot(rest, rest);
      if (squared > squared_error) {
        squared_error = squared;
        fit.worst = i;
      }
      f64 change = dot(speed, speed) + dot(rest, bend);
      if (std::fabs(change) > 1e-12) place[i] = clamp(t - dot(rest, speed) / change, 0., 1.);
    }
  }
  fit.error = std::sqrt(squared_error);
  return fit;
}

// The points where a border turns sharply. In a closed one the last point repeats the first.
std::vector<int> find_corners(const std::vector<Point> &points, bool closed) {
  const int count = static_cast<int>(points.size()), around = count - 1;

  // The direction from point i, over the points before it (-1) or after it (+1).
  auto direction = [&](int i, int way) {
    f64 distance = 0;
    int at = i;
    for (int n = 0; n < count && distance < CORNER_REACH; n++) {
      int next = at + way;
      if (closed) {
        next = (next + around) % around;
      } else if (next < 0 || next > around) {
        break;
      }
      Point step = points[next] - points[at];
      distance += std::sqrt(dot(step, step));
      at = next;
    }
    return points[at] - points[i];
  };

  std::vector<f64> turn(count);
  for (int i = 0; i < count; i++) {
    if (!closed && (i == 0 || i == around)) continue;
    Point back = direction(i, -1), ahead = direction(i, 1);
    f64 cosine = -dot(back, ahead) / (std::sqrt(dot(back, back) * dot(ahead, ahead)) + 1e-12);
    turn[i] = std::acos(clamp(cosine, -1., 1.));
  }

  std::vector<int> corners;
  for (int i = 0; i < count; i++) {
    if (turn[i] <= CORNER || (closed && i == around)) continue;
    f64 sharpest_nearby = 0;
    for (int offset : {-2, -1, 1, 2}) {
      int other = closed ? (i + offset + 2 * around) % around : clamp(i + offset, 0, around);
      sharpest_nearby = std::max(sharpest_nearby, turn[other]);
    }
    bool same_corner = !corners.empty() && i - corners.back() <= 2;
    if (turn[i] >= sharpest_nearby && !same_corner) corners.push_back(i);
  }
  return corners;
}

Curves fit_border(std::vector<Point> points, bool closed, f64 tolerance) {
  int last = static_cast<int>(points.size()) - 1;
  if (last == 1) return {Bezier::line(points[0], points[1])};

  // Where the border starts and ends it has these directions, unless a corner is there.
  bool corner_at_ends = false;
  Point leaving{}, returning{};
  std::vector<int> stops = find_corners(points, closed);
  if (!closed) {
    leaving = unit(points[std::min(2, last)] - points[0]);
    returning = unit(points[std::max(last - 2, 0)] - points[last]);
  } else if (stops.empty()) {
    leaving = unit(points[1] - points[last - 1]);
    returning = leaving * -1.;
  } else {
    // Start at the first corner instead.
    corner_at_ends = true;
    const int first = stops[0];
    points.pop_back();
    std::rotate(points.begin(), points.begin() + first, points.end());
    points.push_back(points[0]);
    for (int &stop : stops) stop -= first;
    stops.erase(stops.begin());
  }
  stops.insert(stops.begin(), 0);
  stops.push_back(last);

  Curves curves;
  for (std::size_t i = 0; i + 1 < stops.size(); i++) {
    int from = stops[i], to = stops[i + 1];
    if (to <= from) continue;
    bool at_start = from == 0 && !corner_at_ends, at_end = to == last && !corner_at_ends;
    fit_smooth(std::span(points).subspan(from, to - from + 1),
               at_start ? leaving : unit(points[from + 1] - points[from]),
               at_end ? returning : unit(points[to - 1] - points[to]), tolerance, curves);
  }
  return curves;
}

}  // namespace

void fit_smooth(std::span<const Point> points, Point leaving, Point returning, f64 tolerance,
                Curves &out) {
  const int count = static_cast<int>(points.size());
  Fit fit = fit_one(points, leaving, returning);
  if (fit.error <= tolerance || count <= 3) {
    out.push_back(fit.curve);
    return;
  }
  int split = clamp(fit.worst, 1, count - 2);
  Point along = unit(points[std::min(split + 2, count - 1)] - points[std::max(split - 2, 0)]);
  fit_smooth(points.first(split + 1), leaving, along * -1., tolerance, out);
  fit_smooth(points.subspan(split), along, returning, tolerance, out);
}

std::vector<Curves> fit_curves(const BorderMap &map, f64 tolerance) {
  std::vector<Curves> curves;
  curves.reserve(map.arcs.size());
  for (const Arc &arc : map.arcs) {
    std::vector<Point> points;
    points.reserve(arc.points.size());
    for (i32 point : arc.points) points.push_back(map.mesh.points[point]);
    curves.push_back(fit_border(std::move(points), arc.closed, tolerance));
  }
  return curves;
}
