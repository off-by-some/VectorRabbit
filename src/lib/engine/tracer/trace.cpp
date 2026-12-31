#include "trace.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "borders/borders.hpp"
#include "fills/fills.hpp"
#include "outlines/outlines.hpp"
#include "progress.hpp"
#include "rendering/rendering.hpp"
#include "segmentation/grain.hpp"
#include "segmentation/segmentation.hpp"
#include "svg/svg.hpp"

namespace {

// How far a curve may be from the border it follows, in pixels of the original.
constexpr f64 CURVE_TOLERANCE = .12;
// Whole numbers when enlarging, so that equal shapes come out equal.
f64 choose_zoom(Size size, f64 max_pixels) {
  f64 room = max_pixels / size.pixels();
  if (room >= 4) return 2;
  return room >= .8 ? 1 : std::sqrt(room);
}

Size scaled(Size size, f64 by) {
  auto scale = [&](int length) { return std::max(1, static_cast<int>(std::lround(length * by))); };
  return {scale(size.width), scale(size.height)};
}

// `opacity` is per region, and empty when nothing is see-through.
std::vector<Shape> to_shapes(const Segmentation &segmentation, const std::vector<Ink> &inks,
                             const std::vector<Paint> &colors, const std::vector<f64> &areas,
                             const std::vector<f64> &opacity, const Shading &shading) {
  std::vector<Shape> shapes;
  shapes.reserve(colors.size());
  for (std::size_t i = 0; i < colors.size(); i++) {
    // A gradient has opacities of its own.
    f64 own_opacity = opacity.empty() || shading[i] ? 1 : opacity[i];
    Shape shape{colors[i], shading[i], own_opacity, areas[i], {}, segmentation.hidden[i] != 0};
    if (!inks.empty()) {
      const InkIndex ink_index = segmentation.inks[i];
      shape.group = ink_index;
      if (ink_index != NO_INK) {
        // Outlines were fitted with the picture's own colors, which keeps edges true. Only now
        // are they painted with the palette's.
        const Ink &ink = inks[ink_index];
        for (int c = 0; c < CHANNELS; c++) shape.color[c] = ink.rgb[c];
        shape.opacity *= ink.alpha / 255.;
      }
    }
    shapes.push_back(std::move(shape));
  }
  return shapes;
}

}  // namespace

Traced trace(Request request) {
  report(Stage::Preparing, 0);
  const f64 zoom = choose_zoom(request.size, request.max_pixels);
  const Size work_size = scaled(request.size, zoom);
  Layers original = split_layers(request.pixels);
  std::vector<std::uint8_t>().swap(request.pixels);
  Layers work = resize_layers(original, request.size, work_size);
  // Grain is a part of the picture. In a photo it cannot be told from texture.
  const Grain grain = request.kind == PictureKind::Photo ? Grain{}
                      : zoom < 1 ? measure_grain(work.image, work_size, zoom)
                                 : measure_grain(original.image, request.size, zoom);
  if (zoom < 1) original = {};  // too large to work with
  const bool see_through = !work.opacity.empty();

  const std::vector<Ink> inks = read_palette(request.palette);
  Segmentation segmentation = segment(work, work_size, inks, std::move(request.labels),
                                      {zoom, request.detail, request.kind, grain});
  const Regions &regions = segmentation.regions;
  const Size size = zoom < 1 ? work_size : request.size;
  Shading blended = inks.empty() ? blend_bands(segmentation, work, work_size,
                                               zoom < 1 ? work : original, size)
                                 : Shading(regions.count);

  report(Stage::DrawingCurves, 0);
  BorderMap map = map_borders(work_size, regions);
  Rendering draft(work_size, segmentation.colors, std::move(work.image), 0);
  relax_borders(map, draft, to_slants(blended, segmentation.colors));
  shift_gradients(blended, segmentation.colors, draft.colors);
  report(Stage::CheckingEdges, 0);
  Shading shading = inks.empty() ? fit_shading(work_size, regions, draft.wanted,
                                               segmentation.loudness, draft.colors)
                                 : Shading(regions.count);
  if (see_through) fit_fades(work_size, regions, work.opacity, shading);
  for (std::size_t i = 0; i < blended.size(); i++) {
    if (blended[i]) shading[i] = std::move(blended[i]);
  }

  // From here on, everything is in pixels of the picture itself, unless that was too large.
  std::vector<Rgb> picture = std::move(zoom < 1 ? draft.wanted : original.image);
  const std::vector<f32> picture_opacity = std::move(zoom < 1 ? work.opacity : original.opacity);
  const Scale scale{static_cast<f64>(size.width) / work_size.width,
                    static_cast<f64>(size.height) / work_size.height};
  for (std::optional<Gradient> &gradient : shading) {
    if (!gradient) continue;
    gradient->from = scale(gradient->from);
    gradient->to = scale(gradient->to);
    gradient->width *= (scale.x + scale.y) / 2;
  }
  const std::vector<Paint> draft_colors = std::move(draft.colors);
  std::vector<Paint> picture_colors = mean_colors(regions, work_size, picture, size);
  Rendering rendering(size, draft_colors, std::move(picture), draft.blur());
  rendering.expected = std::move(picture_colors);
  Outlines outlines =
      draw_outlines(map, scale, to_slants(shading, draft_colors),
                    {CURVE_TOLERANCE * zoom, request.kind, segmentation.noise_share}, rendering);
  shift_gradients(shading, draft_colors, rendering.colors);

  std::vector<f64> opacity;
  if (see_through) {
    opacity = solve_opacity(size, outlines.mesh, picture_opacity, segmentation.opacity,
                            rendering.blur());
    remove_backdrop(work.backdrop, opacity, rendering.colors, shading);
  }
  report(Stage::CheckingEdges, .95);

  std::vector<Border> borders;
  for (std::size_t i = 0; i < map.arcs.size(); i++) {
    borders.push_back({map.arcs[i].sides, std::move(outlines.curves[i])});
  }
  std::string svg = write_svg(
      size, request.size,
      to_shapes(segmentation, inks, rendering.colors, rendering.areas, opacity, shading),
      borders);
  int shapes = static_cast<int>(
      std::count(segmentation.hidden.begin(), segmentation.hidden.end(), 0));
  report(Stage::CheckingEdges, 1);
  return {std::move(svg), std::move(segmentation.labels), shapes};
}
