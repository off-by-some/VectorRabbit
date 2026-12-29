#include "fills.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

f64 to_hundredths(f64 value) { return std::round(value * 100) / 100; }

}  // namespace

void fit_fades(Size size, const Regions &regions, const std::vector<f32> &opacity,
               Shading &shading) {
  struct Sums {  // for a straight line through opacity against place on the gradient
    f64 pixels = 0, place = 0, opacity = 0, place_squared = 0, product = 0;
  };
  std::vector<Sums> sums(regions.count);
  const std::vector<i32> &label = regions.label;
  for (int y = 1; y + 1 < size.height; y++) {
    for (int x = 1; x + 1 < size.width; x++) {
      const std::size_t p = size.at(x, y);
      const i32 region = label[p];
      if (!shading[region] || label[p - 1] != region || label[p + 1] != region ||
          label[p - size.width] != region || label[p + size.width] != region) {
        continue;
      }
      const Gradient &gradient = *shading[region];
      f64 dx = gradient.to.x - gradient.from.x, dy = gradient.to.y - gradient.from.y;
      f64 place = ((x + .5 - gradient.from.x) * dx + (y + .5 - gradient.from.y) * dy) /
                  (dx * dx + dy * dy);
      Sums &sum = sums[region];
      sum.pixels++;
      sum.place += place;
      sum.opacity += opacity[p];
      sum.place_squared += place * place;
      sum.product += place * opacity[p];
    }
  }
  for (i32 i = 0; i < regions.count; i++) {
    if (!shading[i]) continue;
    const Sums &sum = sums[i];
    f64 determinant = sum.pixels * sum.place_squared - sum.place * sum.place;
    f64 change = determinant > 1e-9
                     ? (sum.pixels * sum.product - sum.place * sum.opacity) / determinant
                     : 0;
    f64 at_start = sum.pixels ? (sum.opacity - change * sum.place) / sum.pixels : 1;
    shading[i]->stops[0].opacity = clamp(at_start, 0., 1.);
    shading[i]->stops[1].opacity = clamp(at_start + change, 0., 1.);
  }
}

// The solver knows colors only, so opacity goes in as a gray.
std::vector<f64> solve_opacity(Size size, const Mesh &mesh, const std::vector<f32> &wanted,
                               const std::vector<f64> &before, f64 blur) {
  std::vector<Rgb> gray;
  gray.reserve(wanted.size());
  for (f32 v : wanted) gray.push_back({{v * 255, v * 255, v * 255}});
  std::vector<Paint> grays;
  for (f64 v : before) grays.push_back({{v * 255, v * 255, v * 255}});

  Rendering rendering(size, grays, std::move(gray), blur);
  rendering.expected = std::move(grays);
  for (int i = 0; i < 8; i++) {
    rendering.compare(mesh);
    rendering.improve_colors(mesh);
  }
  std::vector<f64> opacity;
  for (const Paint &color : rendering.colors) opacity.push_back(color[0] / 255);
  return opacity;
}

void remove_backdrop(const Rgb &backdrop, std::vector<f64> &opacity, std::vector<Paint> &colors,
                     Shading &shading) {
  // A faint end of a gradient hardly shows its color, so it leans on the others this much.
  constexpr f64 LEAN = .02;
  for (std::size_t i = 0; i < colors.size(); i++) {
    const f64 visible = std::max(opacity[i], UNSEEN);
    opacity[i] = to_hundredths(opacity[i]);
    for (int c = 0; c < CHANNELS; c++) {
      colors[i][c] = clamp((colors[i][c] - (1 - visible) * backdrop[c]) / visible, 0., 255.);
    }
    if (!shading[i]) continue;

    std::vector<GradientStop> &stops = shading[i]->stops;
    auto visible_part = [&](const GradientStop &stop, int c) {
      return stop.color[c] - (1 - stop.opacity) * backdrop[c];
    };
    for (int c = 0; c < CHANNELS; c++) {
      f64 sum = 0, weight = 0;
      for (const GradientStop &stop : stops) {
        sum += visible_part(stop, c) * stop.opacity;
        weight += stop.opacity * stop.opacity;
      }
      const f64 all = sum / std::max(weight, 1e-6);
      for (GradientStop &stop : stops) {
        f64 level = (visible_part(stop, c) + LEAN * all) / (stop.opacity + LEAN);
        stop.color[c] = clamp(static_cast<int>(std::lround(level)), 0, 255);
      }
    }
    for (GradientStop &stop : stops) stop.opacity = to_hundredths(stop.opacity);
  }
}
