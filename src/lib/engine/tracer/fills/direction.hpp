// The ways a color can change over a picture: along a line, or outwards from a center.
#pragma once

#include <array>
#include <cmath>
#include <vector>

#include "fills.hpp"
#include "geometry.hpp"

// A color with an opacity, all from 0 to 255. Where nothing is see-through, only the first three
// count.
using Tint = std::array<f64, 4>;

struct Sample {  // a pixel to explain
  Point at;
  std::array<f32, 4> tint;
};
using Samples = std::vector<Sample>;

struct Direction {
  enum class Kind { Line, Circle, Oval };
  Kind kind;
  // A line has an angle. A circle has a center: x and y. An oval also has a stretch, as a
  // logarithm, and a tilt.
  std::array<f64, 4> value = {};

  int parameters() const { return kind == Kind::Line ? 1 : kind == Kind::Circle ? 2 : 4; }
};

// How far along a direction points lie, in pixels where the color changes fastest.
class Placer {
 public:
  explicit Placer(const Direction &direction);

  f64 operator()(Point p) const {
    const f64 u = x_.x * p.x + x_.y * p.y + offset_.x;
    if (is_line_) return u;
    const f64 v = y_.x * p.x + y_.y * p.y + offset_.y;
    return std::sqrt(u * u + v * v);
  }

 private:
  bool is_line_;
  Point x_, y_ = {0, 0}, offset_ = {0, 0};
};

// How much each value of a direction changes in one step of a search.
std::array<f64, 4> first_steps(Direction::Kind kind, f64 extent);

// The mean color of all samples at the same place along a direction, for every sample. No change of
// color in that direction can explain more. Empty where all samples are at the same place.
std::vector<Tint> mean_along(const Samples &samples, const Direction &direction, int channels);

// The best direction of every kind. It is judged by how much the colors differ between pixels at
// the same place, so it says nothing about whether they change smoothly or in steps.
std::vector<Direction> find_directions(const Samples &samples, int channels);
