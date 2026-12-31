// Pixels merge while a border costs more than the colors it keeps apart.
#pragma once

#include <span>
#include <vector>

#include "grain.hpp"
#include "segmentation.hpp"

struct Borders {  // between neighboring regions, the lower one first
  std::vector<i32> first, second, length;
};

// The price of a border is per pixel of its length. Every region costs as much as this much border.
constexpr f64 REGION_PRICE = 8;

// How far to look around a pixel. An enlarged picture is looked at twice as widely, so that it is
// the same distance in the original.
struct Lookout {
  int blend;                  // how far a blended edge can reach
  std::span<const int> disc;  // half the width of each row of a disc, for the length of a border
  f64 speck_price;            // what a region of one pixel costs on top, and one of two half of that

  int disc_radius() const { return static_cast<int>(disc.size()) / 2; }
};
Lookout lookout(bool enlarged);

// Everything known about the picture. It only borrows, so it must not outlive what it looks at.
struct Evidence {
  Size size;
  const std::vector<Rgb> &rgb;
  const std::vector<Lab> &lab;
  const std::vector<f32> &loudness;
  Lookout lookout;
  const Grain &grain;
  const std::vector<Rgb> &grained;  // the picture in units of grain, or empty if it has none
};

// `price` is what one pixel of border costs, in squared color difference. Neighbors that differ by
// less than `unseen`, also squared, become one region however large they are.
Regions find_regions(const Evidence &evidence, f64 price, f64 unseen);

Borders find_borders(Size size, const Regions &regions);

// Makes every label one connected shape again, numbered in reading order.
void separate_shapes(Size size, Regions &regions);

// The mean color of every region, listening most to its quiet pixels.
std::vector<Lab> quiet_colors(const Evidence &evidence, const Regions &regions);

// Moves pixels at a border to the neighbor they fit best. A region can end up in several pieces.
// Regions have their quiet colors, measured again as they change, unless `fixed` gives them others.
// Those come from a palette and lie far apart, so there a border's price grows with its contrast.
void improve_borders(const Evidence &evidence, Regions &regions,
                     const std::vector<Lab> *fixed = nullptr);

template <class Space>
struct RegionMeans {
  std::vector<f32> area;
  std::vector<Color<Space, f32>> color;
};

template <class Space>
RegionMeans<Space> region_means(const Regions &regions,
                                const std::vector<Color<Space, f32>> &image) {
  if (static_cast<std::size_t>(regions.count) == image.size()) {  // one region per pixel
    return {std::vector<f32>(regions.count, 1), image};
  }
  std::vector<Color<Space, f64>> sum(regions.count);
  std::vector<i32> pixels(regions.count);
  for (std::size_t p = 0; p < image.size(); p++) {
    i32 region = regions.label[p];
    pixels[region]++;
    for (int c = 0; c < CHANNELS; c++) sum[region][c] += image[p][c];
  }
  RegionMeans<Space> means{{pixels.begin(), pixels.end()},
                           std::vector<Color<Space, f32>>(regions.count)};
  for (i32 i = 0; i < regions.count; i++) {
    for (int c = 0; c < CHANNELS; c++) means.color[i][c] = sum[i][c] / std::max(pixels[i], 1);
  }
  return means;
}
