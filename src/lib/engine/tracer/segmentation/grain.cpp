#include "grain.hpp"

#include <algorithm>
#include <cmath>

#include "regions.hpp"

namespace {

// The one choice in here: how many shapes grain may invent, in a whole picture, on average.
constexpr f64 RISK = .01;

// ------------------------------------------------------------------------------- how loud

// The calmest part of a picture shows its grain best, because there is no detail in it.
constexpr f64 CALMEST = .2;
constexpr f64 CALMEST_SPREAD = .2533471;  // of a normal distribution, that part is within this
constexpr std::size_t MOST_SAMPLES = 200000;
constexpr f64 ROUNDING = 1 / 12.;

using Covariance = std::array<Paint, CHANNELS>;

f64 trace_of(const Covariance &c) { return c[0][0] + c[1][1] + c[2][2]; }

// How far grain moves the mean of `block` by `block` pixels, times how many those are: the same
// for every block if pixels are independent, and more for larger ones if grain comes in blotches.
Covariance spread_of_blocks(const std::vector<Rgb> &picture, Size size, int block) {
  const int columns = size.width - 2 * block + 1, rows = size.height - 2 * block + 1;
  if (columns < 1 || rows < 1) return {};
  const std::size_t places = static_cast<std::size_t>(columns) * rows;
  const std::size_t step = places / MOST_SAMPLES + 1;

  // Four blocks in a square, two added and two taken away. Neither one color nor an even slope
  // leaves anything.
  std::vector<Rgb> left;
  left.reserve(places / step + 1);
  for (std::size_t i = 0; i < places; i += step) {
    const int x = static_cast<int>(i % columns), y = static_cast<int>(i / columns);
    Rgb sum = {};
    for (int v = 0; v < 2 * block; v++) {
      const Rgb *row = &picture[size.at(x, y + v)];
      for (int u = 0; u < 2 * block; u++) {
        const f32 sign = (u < block) == (v < block) ? 1 : -1;
        for (int c = 0; c < CHANNELS; c++) sum[c] += sign * row[u][c];
      }
    }
    left.push_back(sum);
  }

  std::vector<f32> size_of(left.size());
  auto spread = [&](int a, int b, f32 sign) {
    for (std::size_t i = 0; i < left.size(); i++) {
      size_of[i] = std::fabs(a == b ? left[i][a] : left[i][a] + sign * left[i][b]);
    }
    auto calmest = size_of.begin() + static_cast<std::size_t>(CALMEST * (size_of.size() - 1));
    std::nth_element(size_of.begin(), calmest, size_of.end());
    const f64 deviation = *calmest / CALMEST_SPREAD / (2 * block);
    return deviation * deviation;
  };
  Covariance result;
  for (int a = 0; a < CHANNELS; a++) {
    result[a][a] = spread(a, a, 1);
    for (int b = 0; b < a; b++) {
      result[a][b] = result[b][a] = (spread(a, b, 1) - spread(a, b, -1)) / 4;
    }
  }
  return result;
}

// How alike the grain of two pixels is that are `apart`, if it was blurred by `blur`.
f64 alike(int apart, f64 blur) {
  if (!blur) return apart == 0;
  return std::exp(-apart * apart / (4 * blur * blur));
}
// All the pixels that move together, along one axis.
f64 blotch(f64 blur) {
  f64 sum = 1;
  for (int i = 1; i <= 8 * blur + 1; i++) sum += 2 * alike(i, blur);
  return sum;
}
// The part of all grain that `spread_of_blocks` can see: blocks next to each other share some.
f64 visible_part(int block, f64 blur) {
  f64 within = 0, between = 0;
  for (int i = -block; i <= block; i++) {
    within += (block - std::abs(i)) * alike(i, blur);
    between += (block - std::abs(i)) * alike(block + i, blur);
  }
  const f64 part = (within - between) / (block * blotch(blur));
  return part * part;
}

struct Loudness {
  Covariance pixel, blotch;  // of one pixel, and of so many that every blotch is in there whole
};

// Larger blocks see blotches better, but more detail gets in the way. So these are the smallest
// that see enough. Blotches larger than that cannot be told from detail, and are left alone.
Loudness how_loud(const std::vector<Rgb> &picture, Size size) {
  constexpr int SMALLEST = 2, LARGEST = 4;
  constexpr f64 SHARPEST = .3, SOFTEST = 1.5, SOFTER = .05, ENOUGH = .25;
  Covariance smaller = spread_of_blocks(picture, size, SMALLEST);
  for (int block = SMALLEST; block <= LARGEST; block++) {
    const Covariance larger = spread_of_blocks(picture, size, block + 1);
    if (trace_of(smaller) > CHANNELS * ROUNDING) {
      const f64 growth = trace_of(larger) / trace_of(smaller);
      f64 blur = 0;
      for (f64 softer = SHARPEST; softer <= SOFTEST; softer += SOFTER) {
        if (visible_part(block + 1, softer) > growth * visible_part(block, softer)) break;
        blur = softer;
      }
      const f64 part = visible_part(block + 1, blur);
      if (part >= ENOUGH || block == LARGEST) {
        Loudness loudness;
        for (int a = 0; a < CHANNELS; a++) {
          for (int b = 0; b < CHANNELS; b++) {
            loudness.blotch[a][b] = larger[a][b] / part;
            loudness.pixel[a][b] = loudness.blotch[a][b] / (blotch(blur) * blotch(blur));
          }
        }
        return loudness;
      }
    }
    smaller = larger;
  }
  return {};
}

// What turns colors with this covariance into independent ones of spread 1.
std::array<Rgb, CHANNELS> independent(Covariance spread) {
  constexpr f64 MOST_ALIKE = .98;  // channels that always agree would divide by nothing
  for (int a = 0; a < CHANNELS; a++) spread[a][a] += ROUNDING;
  for (int a = 0; a < CHANNELS; a++) {
    for (int b = 0; b < CHANNELS; b++) {
      const f64 most = MOST_ALIKE * std::sqrt(spread[a][a] * spread[b][b]);
      if (a != b) spread[a][b] = clamp(spread[a][b], -most, most);
    }
  }
  Covariance root = {};  // Cholesky, and then its inverse
  for (int a = 0; a < CHANNELS; a++) {
    for (int b = 0; b <= a; b++) {
      f64 rest = spread[a][b];
      for (int k = 0; k < b; k++) rest -= root[a][k] * root[b][k];
      root[a][b] = a == b ? std::sqrt(std::max(rest, ROUNDING / 2)) : rest / root[b][b];
    }
  }
  std::array<Rgb, CHANNELS> inverse = {};
  for (int c = 0; c < CHANNELS; c++) {
    for (int a = 0; a < CHANNELS; a++) {
      f64 rest = a == c;
      for (int k = 0; k < a; k++) rest -= root[a][k] * inverse[k][c];
      inverse[a][c] = static_cast<f32>(rest / root[a][a]);
    }
  }
  return inverse;
}

// ------------------------------------------------------------------------------- how dear

// How many outlines of a length there are on a grid, not counting where they are (OEIS A002931).
// Beyond those that were counted, each step multiplies them by about the same.
constexpr f64 PER_STEP = 2.63815853;
f64 outlines(int length) {
  constexpr f64 COUNTED[] = {1, 2, 7, 28, 124, 588, 2938, 15268, 81826, 449572, 2521270};
  constexpr int SHORTEST = 4, LONGEST = 24;
  if (length <= LONGEST) return COUNTED[(length - SHORTEST) / 2];
  return COUNTED[(LONGEST - SHORTEST) / 2] * std::pow(PER_STEP, length - LONGEST) *
         std::pow(static_cast<f64>(length) / LONGEST, -2.5);
}

// The chance that three independent colors of spread 1 add up, squared, to more than this.
f64 chance_beyond(f64 sum) {
  return std::erfc(std::sqrt(sum / 2)) + std::sqrt(2 * sum / M_PI) * std::exp(-sum / 2);
}

// A shape is worth drawing when its colors differ by more than its border costs. Grain gets a try
// at every outline in every place, so the price has to be high enough for all of them together.
f64 safe_price(Size size, f64 region_price) {
  constexpr int LONGEST = 400;
  const f64 pixels = size.pixels(), around = 2. * (size.width + size.height);
  auto invented = [&](f64 price) {
    f64 sum = 0;
    for (int length = 4; length <= LONGEST; length += 2) {
      sum += pixels * outlines(length) * chance_beyond(price * (length + region_price));
    }
    // Along the edge of the picture a part of the outline is free.
    for (int length = 2; length <= LONGEST; length++) {
      sum += around * std::pow(PER_STEP, length) * std::pow(length, -1.5) *
             chance_beyond(price * (length + region_price));
    }
    return sum;
  };
  f64 low = 0, high = 100;
  for (int i = 0; i < 40; i++) {
    const f64 middle = (low + high) / 2;
    (invented(middle) > RISK ? low : high) = middle;
  }
  return high;
}

}  // namespace

Rgb Grain::measure(const Rgb &color) const {
  Rgb result = {};
  for (int a = 0; a < CHANNELS; a++) {
    for (int b = 0; b < CHANNELS; b++) result[a] += unit[a][b] * color[b];
  }
  return result;
}

f64 Grain::loudness(const Rgb &color) const {
  constexpr f32 STEP = 4;
  std::array<Paint, CHANNELS> slope;  // of CIELAB, for every channel
  for (int a = 0; a < CHANNELS; a++) {
    Rgb more = color, less = color;
    more[a] = std::min(color[a] + STEP, 255.f);
    less[a] = std::max(color[a] - STEP, 0.f);
    const Lab high = to_lab(more), low = to_lab(less);
    for (int c = 0; c < CHANNELS; c++) slope[a][c] = (high[c] - low[c]) / (more[a] - less[a]);
  }
  f64 sum = 0;
  for (int c = 0; c < CHANNELS; c++) {
    for (int a = 0; a < CHANNELS; a++) {
      for (int b = 0; b < CHANNELS; b++) sum += slope[a][c] * spread[a][b] * slope[b][c];
    }
  }
  return std::max(sum / CHANNELS, 0.);
}

Grain measure_grain(const std::vector<Rgb> &picture, Size size, f64 zoom) {
  const Loudness loudness = how_loud(picture, size);
  if (trace_of(loudness.blotch) <= CHANNELS * ROUNDING) return {};
  // Enlarged, a pixel is `zoom` by `zoom`: there is that much more evidence squared, and that much
  // more border. A region costs the same, so for a pixel of the picture it is that much cheaper.
  const f64 enlarged = std::max(zoom, 1.);
  return {safe_price(size, REGION_PRICE / enlarged) * enlarged, independent(loudness.blotch),
          loudness.pixel};
}
