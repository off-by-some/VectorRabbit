// Compression leaves faint rings beside every edge: the stronger the edge, the louder the rings.
#pragma once

#include <vector>

#include "geometry.hpp"
#include "grain.hpp"
#include "picture/picture.hpp"

struct Noise {
  std::vector<f32> loudness;  // per pixel: how far noise alone may move its CIELAB color, squared
  f64 share;                  // the noise beside an edge, as a part of the edge's contrast
};

// Measured on the picture itself, where it is flat but close to an edge. A clean picture measures
// zero, and then nothing in the tracer behaves differently. `zoom` is how much it was enlarged.
// `rgb` is the same picture, to leave out what is only its grain.
Noise measure_noise(const std::vector<Lab> &image, const std::vector<Rgb> &rgb, Size size, f64 zoom,
                    PictureKind kind, const Grain &grain);
