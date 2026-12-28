// Writing the drawing down, in as few characters as keep it true to a hundredth of a pixel.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "fills/fills.hpp"
#include "geometry.hpp"
#include "outlines/outlines.hpp"
#include "picture/picture.hpp"
#include "rendering/rendering.hpp"

struct Shape {  // one region, as it is painted
  Paint color;
  std::optional<Gradient> gradient;  // instead of the color
  f64 opacity;
  f64 area;
  std::optional<int> group;  // to be written together with the others of this number
  bool hidden;
};

struct Border {
  Sides sides;  // indexes of shapes
  Curves curves;
};

// Borders are in pixels of `drawn_size`. The picture opens at `shown_size`, which may differ.
// Large shapes come first. Give either all shapes a group or none: large groups come first too.
std::string write_svg(Size drawn_size, Size shown_size, const std::vector<Shape> &shapes,
                      const std::vector<Border> &borders);
