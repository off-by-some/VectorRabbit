#include "palette.hpp"

#include "progress.hpp"

namespace {

// Recoloring one region can make it worthwhile for the next. Pictures settle long before this many.
constexpr int RECOLOR_ROUNDS = 40;

// Joins neighbors with the same ink, so that every label is again one connected shape.
void join_same_ink(Size size, Regions &regions, std::vector<InkIndex> &ink) {
  std::vector<InkIndex> of_pixel(regions.label.size());
  for (std::size_t p = 0; p < of_pixel.size(); p++) {
    regions.label[p] = of_pixel[p] = ink[regions.label[p]];
  }
  separate_shapes(size, regions);
  ink.resize(regions.count);
  for (std::size_t p = 0; p < of_pixel.size(); p++) ink[regions.label[p]] = of_pixel[p];
}

// Gives regions the ink of a neighbor where the border that saves is worth the extra error.
// Returns whether anything changed.
bool recolor(const Evidence &evidence, const Regions &regions, const std::vector<Ink> &inks,
             std::vector<InkIndex> &ink, f64 price) {
  const std::size_t count = inks.size();
  RegionMeans<Cielab> means = region_means(regions, evidence.lab);
  Borders borders = find_borders(evidence.size, regions);

  std::vector<f32> shared(regions.count * count);  // per region and ink: the border with that ink
  for (std::size_t q = 0; q < borders.first.size(); q++) {
    i32 i = borders.first[q], j = borders.second[q];
    if (ink[j] != NO_INK) shared[i * count + ink[j]] += borders.length[q];
    if (ink[i] != NO_INK) shared[j * count + ink[i]] += borders.length[q];
  }

  std::vector<f32> least(regions.count, 1.f);  // the cost of changing, as a part of what it saves
  std::vector<InkIndex> better(regions.count);
  for (i32 i = 0; i < regions.count; i++) {
    if (ink[i] == NO_INK) continue;
    f32 now = squared_distance(means.color[i], inks[ink[i]].lab);
    for (std::size_t k = 0; k < count; k++) {
      f32 saved = shared[i * count + k];
      if (!saved || k == ink[i]) continue;
      f32 extra = squared_distance(means.color[i], inks[k].lab) - now;
      f32 cost = means.area[i] * extra / (price * (saved + REGION_PRICE));
      if (cost < least[i]) {
        least[i] = cost;
        better[i] = static_cast<InkIndex>(k);
      }
    }
  }

  // Two neighbors never change at once: each counted on the other staying as it is.
  Mask waits(regions.count);
  for (std::size_t q = 0; q < borders.first.size(); q++) {
    i32 i = borders.first[q], j = borders.second[q];
    if (least[i] < 1 && least[j] < 1) waits[least[i] <= least[j] ? j : i] = 1;
  }
  bool any = false;
  for (i32 i = 0; i < regions.count; i++) {
    if (least[i] >= 1 || waits[i]) continue;
    ink[i] = better[i];
    any = true;
  }
  return any;
}

}  // namespace

std::vector<Ink> read_palette(const std::vector<std::uint8_t> &rgba) {
  std::vector<Ink> inks;
  for (std::size_t i = 0; i + 3 < rgba.size(); i += 4) {
    Rgb rgb{{static_cast<f32>(rgba[i]), static_cast<f32>(rgba[i + 1]),
             static_cast<f32>(rgba[i + 2])}};
    inks.push_back({to_lab(rgb), rgb, rgba[i + 3]});
  }
  return inks;
}

std::vector<InkIndex> match_palette(const Evidence &evidence, Regions &regions,
                                    const std::vector<Ink> &inks, const Mask &see_through,
                                    f64 price) {
  report(Stage::MatchingColors, 0);
  std::vector<InkIndex> ink(regions.count, NO_INK);
  {
    RegionMeans<Cielab> means = region_means(regions, evidence.lab);
    for (i32 i = 0; i < regions.count; i++) {
      if (!see_through.empty() && see_through[i]) continue;
      f32 least = 1e30f;
      for (std::size_t k = 0; k < inks.size(); k++) {
        f32 difference = squared_distance(means.color[i], inks[k].lab);
        if (difference < least) {
          least = difference;
          ink[i] = static_cast<InkIndex>(k);
        }
      }
    }
  }
  join_same_ink(evidence.size, regions, ink);

  std::vector<Lab> color = quiet_colors(evidence, regions);
  for (i32 i = 0; i < regions.count; i++) {
    if (ink[i] != NO_INK) color[i] = inks[ink[i]].lab;
  }
  improve_borders(evidence, regions, &color);
  join_same_ink(evidence.size, regions, ink);

  for (int round = 0; round < RECOLOR_ROUNDS; round++) {
    if (!recolor(evidence, regions, inks, ink, price)) break;
    join_same_ink(evidence.size, regions, ink);
  }
  return ink;
}
