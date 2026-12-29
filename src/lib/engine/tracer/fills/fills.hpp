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
  f64 at;  // from 0 to 1
  Color<Srgb, int> color;
  f64 opacity = 1;
};

struct Gradient {
  enum class Kind { Line, Round };
  Kind kind = Kind::Line;
  Point from, to;  // of a round one: its center, and a point on its rim
  f64 width = 0;   // of a round one: its other radius, which makes it a circle or an oval
  std::vector<GradientStop> stops;  // two or more

  // Where a point lies between the first stop and the last: 0 is `from`, and 1 is `to`.
  f64 place(Point p) const;
  Paint color_at(Point p) const;
  f64 opacity_at(Point p) const;
};

// Per region: its gradient, or nothing where one color will do.
using Shading = std::vector<std::optional<Gradient>>;

// Finding the shapes cuts smooth shading into bands. This joins the bands that are really one
// gradient, in `segmentation`, and returns those gradients, in pixels of `work_size`. `picture` is
// the same as `work` before it was enlarged, because only pixels that were measured are evidence.
Shading blend_bands(Segmentation &segmentation, const Layers &work, Size work_size,
                    const Layers &picture, Size size);

// `colors` are those the regions have without gradients: a gradient has to be better.
Shading fit_shading(Size size, const Regions &regions, const std::vector<Rgb> &image,
                    const std::vector<f32> &loudness, const std::vector<Paint> &colors);

// Gradients follow their region when its color changes.
void shift_gradients(Shading &shading, const std::vector<Paint> &before,
                     const std::vector<Paint> &after);

// How a color changes over the picture, so that a gradient is not mistaken for a misplaced edge.
struct Slant {
  Paint offset = {}, per_x = {}, per_y = {};
  // Whatever is not a straight line from one color to another adds this to the offset.
  std::optional<Gradient> curved;

  f64 at(Point p, int c) const {
    f64 flat = offset[c] + p.x * per_x[c] + p.y * per_y[c];
    return curved ? flat + curved->color_at(p)[c] : flat;
  }
};
using Slants = std::vector<Slant>;  // per region, on top of its color; empty when none has any

// What each gradient adds to the color of its region.
Slants to_slants(const Shading &shading, const std::vector<Paint> &colors);

// Takes the shading out of a picture, so that every region has one color. Borders are those of the
// mesh. The result is what `rendering` will want; what it has drawn is overwritten.
void remove_shading(const std::vector<Rgb> &picture, const Mesh &mesh, const Slants &slants,
                    Rendering &rendering);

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
