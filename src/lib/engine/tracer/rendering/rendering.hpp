// Paints regions between their borders, compares that with the picture, and says how the colors
// have to change. Moving borders is up to others: they read it from the error under the borders.
#pragma once

#include <vector>

#include "geometry.hpp"
#include "picture/picture.hpp"

constexpr i32 OUTSIDE = -1;  // instead of a region, beyond the edge of the picture

// The regions to the left and right of a line, going along it, with y pointing down.
struct Sides {
  i32 left, right;

  // Along the edge of the picture, where nothing may move.
  bool is_frame() const { return left == OUTSIDE || right == OUTSIDE; }
};

struct Edge {  // a straight line between two points
  i32 from, to;
  Sides sides;
};

// Lines, and the points they connect.
struct Mesh {
  std::vector<Point> points;
  std::vector<Edge> edges;
};

// The part of a line that lies in one pixel.
struct Crossing {
  f64 from, to;  // along the line, 0 to 1
  f64 x;         // halfway through
  int column, row;

  f64 part() const { return to - from; }
};

// Calls visit(Crossing) for every pixel on the way from a to b.
template <class Visit>
void each_crossing(Point a, Point b, Visit visit) {
  constexpr int MOST_PIXELS = 100000;  // far beyond any picture: a bound for points gone wrong
  constexpr f64 ON_GRID = 1e-10, LEAST_STEP = 1e-9;  // rounding must not keep it in one place
  auto floor = [](f64 v) { return __builtin_floor(v); };
  f64 dx = b.x - a.x, dy = b.y - a.y, t = 0;
  f64 per_x = dx != 0 ? 1 / dx : 0, per_y = dy != 0 ? 1 / dy : 0;
  for (int n = 0; t < 1 && n < MOST_PIXELS; n++) {
    f64 x = a.x + t * dx, y = a.y + t * dy, next = 1;
    if (dx > 0) {
      next = std::min(next, (floor(x + ON_GRID) + 1 - a.x) * per_x);
    } else if (dx < 0) {
      next = std::min(next, (-floor(-(x - ON_GRID)) - 1 - a.x) * per_x);
    }
    if (dy > 0) {
      next = std::min(next, (floor(y + ON_GRID) + 1 - a.y) * per_y);
    } else if (dy < 0) {
      next = std::min(next, (-floor(-(y - ON_GRID)) - 1 - a.y) * per_y);
    }
    next = std::max(next, t + LEAST_STEP);
    f64 middle = 0.5 * (t + next), middle_x = a.x + middle * dx;
    visit(Crossing{t, next, middle_x, static_cast<int>(floor(middle_x)),
                   static_cast<int>(floor(a.y + middle * dy))});
    t = next;
  }
}

enum class BlurSearch { Everywhere, Nearby };  // nearby: around the blur it has now

class Rendering {
 public:
  // `blur` is how soft the edges of the picture are: the spread of a Gaussian, in pixels.
  Rendering(Size size, std::vector<Paint> colors, std::vector<Rgb> wanted, f64 blur);

  std::vector<Paint> colors;    // per region
  std::vector<Paint> expected;  // per region: what small ones lean towards; empty for no opinion
  std::vector<f64> areas;       // per region, as of the last improve_colors
  std::vector<Rgb> wanted;      // the picture to compare with

  Size size() const { return size_; }
  f64 blur() const { return blur_; }
  const std::vector<Rgb> &drawn() const { return drawn_; }
  const std::vector<Rgb> &error() const { return error_; }

  // Draws without blur, in these colors, into drawn().
  void paint(const std::vector<Point> &points, const std::vector<Edge> &edges,
             const std::vector<Paint> &with);

  // Draws in its own colors, and blurs that into error() = drawing - wanted. Returns its squared sum.
  f64 compare(const std::vector<Point> &points, const std::vector<Edge> &edges);
  f64 compare(const Mesh &mesh) { return compare(mesh.points, mesh.edges); }

  // Turns error() into how it changes with the sharp drawing. Only the first call after a
  // comparison does something.
  void trace_error_back();

  // One step of every color towards the picture, from the last comparison with this mesh. This
  // overwrites drawn() and traces the error back, so compare again before using either.
  void improve_colors(const Mesh &mesh);
  // The same, followed by that comparison.
  void improve_and_compare(const Mesh &mesh) {
    improve_colors(mesh);
    compare(mesh);
  }

  // Finds the blur that explains the picture best. error() is meaningless afterwards.
  void estimate_blur(const Mesh &mesh, BlurSearch search);

 private:
  f64 compare_drawn();

  Size size_;
  f64 blur_;
  bool traced_back_ = false;
  std::vector<Rgb> drawn_, error_;
};
