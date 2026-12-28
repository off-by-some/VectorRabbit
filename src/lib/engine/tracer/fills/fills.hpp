// What regions are filled with: one color or a gradient, and how see-through that is.
#pragma once

#include <optional>
#include <vector>

#include "geometry.hpp"
#include "picture/picture.hpp"
#include "rendering/rendering.hpp"
#include "segmentation/segmentation.hpp"

// ------------------------------------------------------------------------------- gradients

struct GradientStop {
  Color<Srgb, int> color;
  f64 opacity = 1;
};

struct Gradient {
  Point from, to;
  GradientStop start, end;
};

// Per region: its gradient, or nothing where one color will do.
using Shading = std::vector<std::optional<Gradient>>;

// `colors` are those the regions have without gradients: a gradient has to be better.
Shading fit_shading(Size size, const Regions &regions, const std::vector<Rgb> &image,
                    const std::vector<f32> &loudness, const std::vector<Paint> &colors);

// Gradients follow their region when its color changes.
void shift_gradients(Shading &shading, const std::vector<Paint> &before,
                     const std::vector<Paint> &after);

// How a color changes over the picture, so that a gradient is not mistaken for a misplaced edge.
struct Slant {
  Paint offset = {}, per_x = {}, per_y = {};

  f64 at(Point p, int c) const { return offset[c] + p.x * per_x[c] + p.y * per_y[c]; }
};
using Slants = std::vector<Slant>;  // per region, on top of its color; empty when none has any

// What each gradient adds to the color of its region.
Slants to_slants(const Shading &shading, const std::vector<Paint> &colors);

// ------------------------------------------------------------------------------- opacity

// Finds how see-through each gradient is at either end.
void fit_fades(Size size, const Regions &regions, const std::vector<f32> &opacity,
               Shading &shading);

// Solves for the opacity of every region, the way its color was, from what it was before.
std::vector<f64> solve_opacity(Size size, const Mesh &mesh, const std::vector<f32> &wanted,
                               const std::vector<f64> &before, f64 blur);

// Takes the backdrop out of all colors, and rounds every opacity to what is written.
void remove_backdrop(const Rgb &backdrop, std::vector<f64> &opacity, std::vector<Paint> &colors,
                     Shading &shading);
