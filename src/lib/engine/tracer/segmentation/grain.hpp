// Grain is there in flat areas too, unlike the rings of compression in noise.hpp. Enough of it
// looks like shapes. So it has a price of its own: the lowest at which grain alone would hardly
// ever pay for a shape.
#pragma once

#include <array>
#include <vector>

#include "geometry.hpp"
#include "picture/picture.hpp"

struct Grain {
  // Per pixel of border, like the other prices, but for colors in units of grain. Zero when there
  // is no grain, and then nothing in the tracer behaves differently.
  f64 price = 0;
  // Turns a color into those units: channels are independent, and grain moves each of them by 1.
  std::array<Rgb, CHANNELS> unit = {};
  // How far it moves a single pixel, squared, between any two channels.
  std::array<Paint, CHANNELS> spread = {};

  explicit operator bool() const { return price > 0; }
  Rgb measure(const Rgb &color) const;
  // How far it moves a color in CIELAB, squared, per channel.
  f64 loudness(const Rgb &color) const;
};

// `zoom` is how much the picture will be enlarged before the price is paid.
Grain measure_grain(const std::vector<Rgb> &picture, Size size, f64 zoom);
