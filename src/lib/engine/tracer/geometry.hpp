// Numbers, sizes and points, for every stage.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

using i32 = std::int32_t;
using f32 = float;
using f64 = double;

// A yes or no for each element. Bytes, because std::vector<bool> packs bits and is slow to write.
using Mask = std::vector<std::uint8_t>;

template <class T>
T clamp(T value, T low, T high) {
  return std::min(std::max(value, low), high);
}

struct Size {
  int width, height;

  std::size_t pixels() const { return static_cast<std::size_t>(width) * height; }
  std::size_t at(int x, int y) const { return static_cast<std::size_t>(y) * width + x; }
  bool contains(int x, int y) const { return x >= 0 && y >= 0 && x < width && y < height; }
};

struct Point {
  f64 x, y;
};

inline Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
inline Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }
inline Point operator*(Point a, f64 scale) { return {a.x * scale, a.y * scale}; }
inline f64 dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }
inline f64 length(Point a) { return std::hypot(a.x, a.y); }
inline Point unit(Point a) { return a * (1 / (length(a) + 1e-12)); }
inline Point across(Point a) { return {-a.y, a.x}; }

inline Point polar(f64 angle) { return {std::cos(angle), std::sin(angle)}; }
inline f64 angle_of(Point a) { return std::atan2(a.y, a.x); }
// The same angle, between minus and plus half a turn.
inline f64 wrap(f64 angle) { return angle - 2 * M_PI * std::floor(angle / (2 * M_PI) + .5); }

// Whether a point may move along each axis: 1 or 0, to multiply a movement by.
struct Freedom {
  f64 x, y;
};

// From one size of the same picture to another.
struct Scale {
  f64 x, y;

  Point operator()(Point p) const { return {p.x * x, p.y * y}; }
};
