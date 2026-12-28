// The borders as a designer would draw them: lines, smooth curves and corners, circles and
// ellipses. Curves are fitted to the borders, and then measured against the picture itself, which
// decides how simple they can be.
#pragma once

#include <vector>

#include "borders/borders.hpp"
#include "fills/fills.hpp"
#include "geometry.hpp"
#include "picture/picture.hpp"
#include "rendering/rendering.hpp"

struct Bezier {
  Point start, start_handle, end_handle, end;

  static Bezier line(Point from, Point to) { return {from, from, to, to}; }

  Point at(f64 t) const {
    f64 u = 1 - t;
    return start * (u * u * u) + start_handle * (3 * t * u * u) + end_handle * (3 * t * t * u) +
           end * (t * t * t);
  }
};
using Curves = std::vector<Bezier>;  // each starts where the one before ends

struct OutlineOptions {
  f64 curve_tolerance;  // how far a curve may be from the border it follows, in pixels of the map
  PictureKind kind;
  f64 noise_share;  // as in Segmentation
};

struct Outlines {
  std::vector<Curves> curves;  // per arc of the map
  Mesh mesh;                   // the same outlines, as short straight edges
};

// `scale` goes from pixels of the map to those of the picture. `rendering` has that picture, and
// gets the colors, areas and blur that go with the outlines. Its `wanted` is used up on the way.
Outlines draw_outlines(const BorderMap &map, Scale scale, const Slants &slants,
                       const OutlineOptions &options, Rendering &rendering);
