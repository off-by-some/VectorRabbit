#include "segmentation.hpp"

#include <algorithm>
#include <utility>

#include "noise.hpp"
#include "palette.hpp"
#include "regions.hpp"

namespace {

// What a pixel of border costs at normal detail, in squared color difference.
constexpr f64 BORDER_PRICE = 37;
// With a palette, regions fainter than this are left out rather than given an ink.
constexpr f64 TOO_FAINT_FOR_INK = .1;

std::vector<Lab> to_lab(const std::vector<Rgb> &image) {
  std::vector<Lab> lab;
  lab.reserve(image.size());
  for (const Rgb &color : image) lab.push_back(to_lab(color));
  return lab;
}

Regions from_labels(std::vector<i32> labels) {
  i32 count = 1 + *std::max_element(labels.begin(), labels.end());
  return {std::move(labels), count};
}

// The mean opacity of every region.
std::vector<f64> region_opacity(const Regions &regions, const std::vector<f32> &opacity) {
  std::vector<f64> mean(regions.count), pixels(regions.count);
  for (std::size_t p = 0; p < opacity.size(); p++) {
    mean[regions.label[p]] += opacity[p];
    pixels[regions.label[p]]++;
  }
  for (i32 i = 0; i < regions.count; i++) mean[i] /= std::max(pixels[i], 1.);
  return mean;
}

// Matches a palette against the colors themselves, not their mix with the backdrop.
void unmix(const Layers &layers, const Regions &regions, const std::vector<f64> &opacity,
           std::vector<Lab> &lab) {
  constexpr f64 SOLID = .99, TOO_FAINT_TO_TELL = .05;
  for (std::size_t p = 0; p < lab.size(); p++) {
    if (opacity[regions.label[p]] >= SOLID || layers.opacity[p] <= TOO_FAINT_TO_TELL) continue;
    lab[p] = to_lab(without_backdrop(layers.image[p], layers.opacity[p], layers.backdrop));
  }
}

std::vector<Paint> to_paint(const std::vector<Rgb> &colors) {
  std::vector<Paint> paint;
  paint.reserve(colors.size());
  for (const Rgb &color : colors) paint.push_back({{color[0], color[1], color[2]}});
  return paint;
}

}  // namespace

Segmentation segment(const Layers &layers, Size size, const std::vector<Ink> &inks,
                     std::vector<i32> labels, const SegmentationOptions &options) {
  std::vector<Lab> lab = to_lab(layers.image);
  const Grain &grain = options.grain;
  Noise noise = measure_noise(lab, layers.image, size, options.zoom, options.kind, grain);
  std::vector<Rgb> grained;
  if (grain) {
    grained.reserve(layers.image.size());
    for (const Rgb &color : layers.image) grained.push_back(grain.measure(color));
  }
  const Evidence evidence{size,  layers.image, lab, noise.loudness, lookout(options.zoom > 1.5),
                          grain, grained};
  const f64 price = BORDER_PRICE * options.zoom / (options.detail * options.detail);
  // Paint drifts a little within one shape. In a photo that can be all there is to see.
  const f64 noticeable = options.kind == PictureKind::Photo ? 0 : JUST_NOTICEABLE / options.detail;

  Segmentation found;
  found.regions = labels.size() == size.pixels()
                      ? from_labels(std::move(labels))
                      : find_regions(evidence, price, noticeable * noticeable);
  found.labels = found.regions.label;
  found.hidden.resize(found.regions.count);
  if (!layers.opacity.empty()) {
    const std::vector<f64> opacity = region_opacity(found.regions, layers.opacity);
    const f64 least = inks.empty() ? UNSEEN : TOO_FAINT_FOR_INK;
    for (std::size_t i = 0; i < opacity.size(); i++) found.hidden[i] = opacity[i] < least;
    if (!inks.empty()) unmix(layers, found.regions, opacity, lab);
  }
  if (!inks.empty()) {
    found.inks = match_palette(evidence, found.regions, inks, found.hidden, price);
    found.hidden.clear();
    for (InkIndex ink : found.inks) found.hidden.push_back(ink == NO_INK || !inks[ink].alpha);
  }
  found.colors = to_paint(region_means(found.regions, layers.image).color);
  if (!layers.opacity.empty()) found.opacity = region_opacity(found.regions, layers.opacity);
  found.loudness = std::move(noise.loudness);
  found.noise_share = noise.share;
  return found;
}

void join_regions(Segmentation &segmentation, const std::vector<i32> &together,
                  const Layers &layers, Size size) {
  Regions &regions = segmentation.regions;
  const std::vector<i32> before = regions.label;
  for (i32 &label : regions.label) label = together[label];
  separate_shapes(size, regions);
  const Mask hidden_before = std::exchange(segmentation.hidden, Mask(regions.count));
  for (std::size_t p = 0; p < before.size(); p++) {
    segmentation.hidden[regions.label[p]] = hidden_before[before[p]];
  }
  segmentation.colors = to_paint(region_means(regions, layers.image).color);
  if (!layers.opacity.empty()) segmentation.opacity = region_opacity(regions, layers.opacity);
}

std::vector<Paint> mean_colors(const Regions &regions, Size size, const std::vector<Rgb> &picture,
                               Size picture_size) {
  std::vector<Paint> mean(regions.count);
  std::vector<f64> pixels(regions.count);
  for (int y = 0; y < size.height; y++) {
    for (int x = 0; x < size.width; x++) {
      const i32 region = regions.label[size.at(x, y)];
      const Rgb &color = picture[picture_size.at(x * picture_size.width / size.width,
                                                 y * picture_size.height / size.height)];
      pixels[region]++;
      for (int c = 0; c < CHANNELS; c++) mean[region][c] += color[c];
    }
  }
  for (i32 i = 0; i < regions.count; i++) {
    for (int c = 0; c < CHANNELS; c++) mean[i][c] /= std::max(pixels[i], 1.);
  }
  return mean;
}
