// Pictures as they come in: their pixels, the colors those have, and what is see-through.
#pragma once

#include <cstdint>
#include <vector>

#include "geometry.hpp"

enum class PictureKind { Artwork, Photo };

// ------------------------------------------------------------------------------- colors
// They know their color space, so that sRGB and CIELAB cannot be mixed up.

constexpr int CHANNELS = 3;

struct Srgb;    // 0 to 255
struct Cielab;  // distances are what the eye sees

template <class Space, class T>
struct Color {
  T channel[CHANNELS];

  T &operator[](int c) { return channel[c]; }
  const T &operator[](int c) const { return channel[c]; }
};

using Rgb = Color<Srgb, f32>;
using Lab = Color<Cielab, f32>;
using Paint = Color<Srgb, f64>;  // the color of a region, while it is being solved for

// The CIELAB difference the eye can just notice, as in ../../../editing/edit.js.
constexpr f64 JUST_NOTICEABLE = 2.3;

// How far noise is believed to move a color, in sRGB levels.
constexpr f64 COLOR_NOISE = 8;

template <class Space, class T>
T squared_distance(const Color<Space, T> &a, const Color<Space, T> &b) {
  T sum = 0;
  for (int c = 0; c < CHANNELS; c++) sum += (a[c] - b[c]) * (a[c] - b[c]);
  return sum;
}

Lab to_lab(const Rgb &color);

// An image as one long row of numbers, for loops that treat every channel alike.
// Safe because a Color holds nothing but its channels, so they lie end to end.
static_assert(sizeof(Rgb) == CHANNELS * sizeof(f32));
inline f32 *flat(std::vector<Rgb> &image) { return image.data()->channel; }
inline const f32 *flat(const std::vector<Rgb> &image) { return image.data()->channel; }

// ------------------------------------------------------------------------------- layers
// Pictures with see-through parts are traced over a plain backdrop that is unlike the picture.
// In the end that is taken out of the colors again.

constexpr f64 UNSEEN = .01;  // an opacity below which nothing is visible

struct Layers {
  std::vector<Rgb> image;    // over the backdrop
  std::vector<f32> opacity;  // per pixel, 0 to 1; empty when nothing is see-through
  Rgb backdrop;              // only used where something is
};

// `rgba` has four bytes for every pixel, with colors that are not multiplied by their opacity.
Layers split_layers(const std::vector<std::uint8_t> &rgba);

// The color itself, without the part of the backdrop that shows through.
Rgb without_backdrop(const Rgb &color, f32 opacity, const Rgb &backdrop);

// Cubic when enlarging, the mean of the area when shrinking. Colors stay within 0 to 255.
Layers resize_layers(const Layers &layers, Size from, Size to);
