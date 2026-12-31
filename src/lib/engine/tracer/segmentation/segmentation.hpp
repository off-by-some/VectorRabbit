// Finding the shapes: which pixels belong together, and in what color, with or without a palette.
#pragma once

#include <cstdint>
#include <vector>

#include "geometry.hpp"
#include "grain.hpp"
#include "picture/picture.hpp"

// Every pixel belongs to one region, and every region is one connected shape.
struct Regions {
  std::vector<i32> label;  // per pixel, 0 to count - 1
  i32 count = 0;
};

struct Ink {
  Lab lab;
  Rgb rgb;
  int alpha;  // 0 to 255
};

// Which ink each region gets, or NO_INK for areas of the picture that are see-through.
using InkIndex = std::uint8_t;
constexpr InkIndex NO_INK = 255;

// Four bytes for every ink: red, green, blue and alpha. Fewer than NO_INK inks.
std::vector<Ink> read_palette(const std::vector<std::uint8_t> &rgba);

struct SegmentationOptions {
  f64 zoom;    // how much the picture was enlarged before
  f64 detail;  // 1 is normal, and more finds smaller and fainter shapes
  PictureKind kind;
  Grain grain;
};

struct Segmentation {
  Regions regions;
  std::vector<i32> labels;     // per pixel: its region before the palette joined any
  std::vector<InkIndex> inks;  // per region; empty without a palette
  Mask hidden;                 // per region: see-through, so not to be drawn
  std::vector<Paint> colors;   // per region: the mean of its pixels
  std::vector<f64> opacity;    // per region: the mean, 0 to 1; empty when nothing is see-through

  // Compression leaves faint rings beside every edge. This is how loud they are.
  std::vector<f32> loudness;  // per pixel: how far noise alone may move its color, squared
  f64 noise_share;            // the noise beside an edge, as a part of the edge's contrast
};

// `labels` are those of an earlier result for the same picture and options, to skip the search.
// They are ignored when there is not one for every pixel. `inks` is empty for any color.
Segmentation segment(const Layers &layers, Size size, const std::vector<Ink> &inks,
                     std::vector<i32> labels, const SegmentationOptions &options);

// Makes one region of neighbors that have the same number in `together`, which is one of their own.
// Where they do not touch, they stay apart. All regions get new numbers.
void join_regions(Segmentation &segmentation, const std::vector<i32> &together,
                  const Layers &layers, Size size);

// The mean color of every region in a picture of another size than the regions were found in.
std::vector<Paint> mean_colors(const Regions &regions, Size size, const std::vector<Rgb> &picture,
                               Size picture_size);
