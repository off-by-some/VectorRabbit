#include "picture.hpp"

#include <algorithm>
#include <array>
#include <cmath>

// ------------------------------------------------------------------------------- colors

namespace {

constexpr int LINEAR_STEPS = 4096, ROOT_STEPS = 16384;

// Every pixel is converted, and pow and cbrt are slow, so both curves are read from tables.
struct Tables {
  f32 linear[LINEAR_STEPS + 1];
  f32 root[ROOT_STEPS + 2];

  Tables() {
    for (int i = 0; i <= LINEAR_STEPS; i++) {
      f64 v = i / static_cast<f64>(LINEAR_STEPS);
      linear[i] = v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    }
    for (int i = 0; i <= ROOT_STEPS + 1; i++) {
      f64 v = i / static_cast<f64>(ROOT_STEPS);
      root[i] = v > 0.008856 ? std::cbrt(v) : 7.787 * v + 16.0 / 116;
    }
  }
};
const Tables TABLES;

inline f32 between(const f32 *table, int i, f32 at) {
  return table[i] + (at - i) * (table[i + 1] - table[i]);
}
inline f32 linear(f32 level) {
  f32 at = clamp(level, 0.f, 255.f) * (LINEAR_STEPS / 255.f);
  return between(TABLES.linear, std::min(static_cast<int>(at), LINEAR_STEPS - 1), at);
}
inline f32 root(f32 value) {
  f32 at = value * ROOT_STEPS;
  return between(TABLES.root, std::min(static_cast<int>(at), ROOT_STEPS), at);
}

}  // namespace

Lab to_lab(const Rgb &color) {
  f32 r = linear(color[0]), g = linear(color[1]), b = linear(color[2]);
  f32 x = root((0.412453f * r + 0.357580f * g + 0.180423f * b) / 0.950456f);
  f32 y = root(0.212671f * r + 0.715160f * g + 0.072169f * b);
  f32 z = root((0.019334f * r + 0.119193f * g + 0.950227f * b) / 1.088754f);
  return {{116 * y - 16, 500 * (x - y), 200 * (y - z)}};
}

// ------------------------------------------------------------------------------- resizing

namespace {

// What one output pixel is made of, along one axis.
struct Tap {
  int first;
  std::vector<f32> weights;
};

Tap cubic_tap(f64 center) {
  const f64 A = -0.75;
  int before = static_cast<int>(std::floor(center));
  f64 f = center - before, g = 1 - f;
  f64 far = ((A * (f + 1) - 5 * A) * (f + 1) + 8 * A) * (f + 1) - 4 * A;
  f64 near = ((A + 2) * f - (A + 3)) * f * f + 1;
  f64 next = ((A + 2) * g - (A + 3)) * g * g + 1;
  return {before - 1,
          {static_cast<f32>(far), static_cast<f32>(near), static_cast<f32>(next),
           static_cast<f32>(1 - far - near - next)}};
}

Tap mean_tap(int i, f64 scale, int source) {
  f64 start = i * scale, end = (i + 1) * scale;
  Tap tap{static_cast<int>(std::floor(start)), {}};
  // Rounding can push a whole number just past itself, which would reach for one pixel too many.
  int stop = std::min(source, static_cast<int>(std::ceil(end - 1e-9)));
  for (int j = tap.first; j < stop; j++) {
    f64 covered = std::min(end, j + 1.0) - std::max(start, static_cast<f64>(j));
    tap.weights.push_back(covered / scale);
  }
  return tap;
}

std::vector<Tap> make_taps(int source, int target) {
  std::vector<Tap> taps;
  taps.reserve(target);
  f64 scale = static_cast<f64>(source) / target;
  for (int i = 0; i < target; i++) {
    taps.push_back(scale <= 1 ? cubic_tap((i + 0.5) * scale - 0.5)
                              : mean_tap(i, scale, source));
  }
  return taps;
}

void resize_flat(const f32 *in, f32 *out, int channels, Size from, Size to) {
  const std::size_t row = static_cast<std::size_t>(to.width) * channels;
  std::vector<f32> narrowed(row * from.height);

  auto taps = make_taps(from.width, to.width);
  for (int y = 0; y < from.height; y++) {
    for (int x = 0; x < to.width; x++) {
      const Tap &tap = taps[x];
      for (int c = 0; c < channels; c++) {
        f32 sum = 0;
        for (int j = 0; j < static_cast<int>(tap.weights.size()); j++) {
          int source = clamp(tap.first + j, 0, from.width - 1);
          sum += tap.weights[j] * in[from.at(source, y) * channels + c];
        }
        narrowed[to.at(x, y) * channels + c] = sum;
      }
    }
  }

  taps = make_taps(from.height, to.height);
  for (int y = 0; y < to.height; y++) {
    f32 *target = out + y * row;
    for (int j = 0; j < static_cast<int>(taps[y].weights.size()); j++) {
      const f32 *source = &narrowed[clamp(taps[y].first + j, 0, from.height - 1) * row];
      f32 weight = taps[y].weights[j];
      for (std::size_t i = 0; i < row; i++) target[i] += weight * source[i];
    }
  }
}

std::vector<f32> resize(const std::vector<f32> &image, Size from, Size to) {
  std::vector<f32> out(to.pixels());
  resize_flat(image.data(), out.data(), 1, from, to);
  return out;
}

std::vector<Rgb> resize(const std::vector<Rgb> &image, Size from, Size to) {
  std::vector<Rgb> out(to.pixels());
  resize_flat(flat(image), flat(out), CHANNELS, from, to);
  return out;
}

}  // namespace

Layers resize_layers(const Layers &layers, Size from, Size to) {
  Layers resized{resize(layers.image, from, to), {}, layers.backdrop};
  if (!layers.opacity.empty()) resized.opacity = resize(layers.opacity, from, to);
  for (Rgb &color : resized.image) {
    for (f32 &v : color.channel) v = clamp(v, 0.f, 255.f);
  }
  return resized;
}

// ------------------------------------------------------------------------------- layers

namespace {

// The primary color that is furthest from every color in the picture.
Rgb unlike(const std::vector<Rgb> &image, const std::vector<f32> &opacity) {
  constexpr std::size_t SAMPLES = 5000;
  constexpr int PRIMARIES = 8;
  auto primary = [](int i) {  // one bit for each channel, red first
    Paint color;
    for (int c = 0; c < CHANNELS; c++) color[c] = (i >> (CHANNELS - 1 - c) & 1) * 255.;
    return color;
  };
  auto is_solid = [](f32 value) { return value > .5; };

  std::size_t solid = std::count_if(opacity.begin(), opacity.end(), is_solid);
  std::size_t every = std::max<std::size_t>(1, solid / SAMPLES), seen = 0;
  std::array<f64, PRIMARIES> nearest;  // from each primary to the picture
  nearest.fill(1e300);
  for (std::size_t p = 0; p < image.size(); p++) {
    if (!is_solid(opacity[p]) || seen++ % every) continue;
    Paint color{{image[p][0], image[p][1], image[p][2]}};
    for (int i = 0; i < PRIMARIES; i++) {
      nearest[i] = std::min(nearest[i], squared_distance(color, primary(i)));
    }
  }
  auto furthest = std::max_element(nearest.begin(), nearest.end()) - nearest.begin();
  Paint color = primary(static_cast<int>(furthest));
  return {{static_cast<f32>(color[0]), static_cast<f32>(color[1]), static_cast<f32>(color[2])}};
}

}  // namespace

Layers split_layers(const std::vector<std::uint8_t> &rgba) {
  const std::size_t pixels = rgba.size() / 4;
  Layers layers{std::vector<Rgb>(pixels), {}, {}};
  bool see_through = false;
  for (std::size_t p = 0; p < pixels; p++) {
    for (int c = 0; c < CHANNELS; c++) layers.image[p][c] = rgba[p * 4 + c];
    see_through |= rgba[p * 4 + 3] < 255;
  }
  if (!see_through) return layers;

  layers.opacity.resize(pixels);
  for (std::size_t p = 0; p < pixels; p++) layers.opacity[p] = rgba[p * 4 + 3] / 255.f;
  layers.backdrop = unlike(layers.image, layers.opacity);
  for (std::size_t p = 0; p < pixels; p++) {
    f32 opacity = layers.opacity[p];
    for (int c = 0; c < CHANNELS; c++) {
      f32 &v = layers.image[p][c];
      v = v * opacity + layers.backdrop[c] * (1 - opacity);
    }
  }
  return layers;
}

Rgb without_backdrop(const Rgb &color, f32 opacity, const Rgb &backdrop) {
  Rgb own;
  for (int c = 0; c < CHANNELS; c++) {
    f64 rest = color[c] - (1 - opacity) * static_cast<f64>(backdrop[c]);
    own[c] = clamp(rest / opacity, 0., 255.);
  }
  return own;
}
