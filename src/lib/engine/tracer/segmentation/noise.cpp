#include "noise.hpp"

namespace {

// The loudest that noise is believed to be, as a part of the contrast of the edge.
constexpr f64 LOUDEST = 0.15;
// In a photo much of what sounds like noise is texture, so only this part of it is noise.
constexpr f64 PHOTO_SHARE = 0.15;

// Noise is measured where the colors near a pixel differ little, but those further away a lot.
constexpr f64 NEAR = 2, FAR = 8;
constexpr f32 EDGE_CONTRAST = 20, FLAT_PART = .35f;
constexpr std::size_t SAMPLE_EVERY = 7, ENOUGH_SAMPLES = 100;
// A range of values is about three times their spread.
constexpr f64 RANGE_TO_SPREAD = 3;
// How far apart grain alone moves the colors near a pixel, for its spread in one channel. That is
// 6 most of the time, and more than this for one pixel in a hundred.
constexpr f64 GRAIN_RANGE = 8;

// Sliding maximum over 2 * reach + 1 pixels, along both axes (van Herk): blocks of that length keep
// their running maximum from either end, and any window is the end of one block and the start of the next.
void spread_maximum(std::vector<f32> &values, Size size, int reach) {
  std::vector<f32> forward, backward;
  auto along = [&](f32 *first, int count, std::size_t stride) {
    int window = 2 * reach + 1, padded = count + 2 * reach;
    forward.assign(padded, -1e30f);
    for (int i = 0; i < count; i++) forward[i + reach] = first[i * stride];
    backward = forward;
    for (int i = 1; i < padded; i++) {
      if (i % window) forward[i] = std::max(forward[i], forward[i - 1]);
    }
    for (int i = padded - 2; i >= 0; i--) {
      if ((i + 1) % window) backward[i] = std::max(backward[i], backward[i + 1]);
    }
    for (int i = 0; i < count; i++) {
      first[i * stride] = std::max(backward[i], forward[i + window - 1]);
    }
  };
  for (int y = 0; y < size.height; y++) along(&values[size.at(0, y)], size.width, 1);
  for (int x = 0; x < size.width; x++) along(&values[x], size.height, size.width);
}

// How much the colors around every pixel differ.
std::vector<f32> contrast(const std::vector<Lab> &image, Size size, f64 distance) {
  int reach = std::max(1, static_cast<int>(std::lround(distance)));
  std::vector<f32> range(image.size()), high(image.size()), low(image.size());
  for (int c = 0; c < CHANNELS; c++) {
    for (std::size_t p = 0; p < image.size(); p++) {
      high[p] = image[p][c];
      low[p] = -high[p];  // the maximum of the negatives is the minimum
    }
    spread_maximum(high, size, reach);
    spread_maximum(low, size, reach);
    for (std::size_t p = 0; p < image.size(); p++) {
      f32 difference = high[p] + low[p];
      range[p] += difference * difference;
    }
  }
  for (f32 &v : range) v = std::sqrt(v);
  return range;
}

}  // namespace

Noise measure_noise(const std::vector<Lab> &image, const std::vector<Rgb> &rgb, Size size, f64 zoom,
                    PictureKind kind, const Grain &grain) {
  std::vector<f32> far = contrast(image, size, FAR * zoom), samples;
  {
    std::vector<f32> near = contrast(image, size, NEAR * zoom);
    for (std::size_t p = 0; p < image.size(); p += SAMPLE_EVERY) {
      if (far[p] <= EDGE_CONTRAST || near[p] >= FLAT_PART * far[p]) continue;
      f32 rings = near[p];
      if (grain) {
        const f64 rest = rings * rings - GRAIN_RANGE * GRAIN_RANGE * grain.loudness(rgb[p]);
        rings = static_cast<f32>(std::sqrt(std::max(rest, 0.)));
      }
      samples.push_back(rings / far[p]);
    }
  }

  f64 level = 0;
  if (samples.size() > ENOUGH_SAMPLES) {
    auto median = samples.begin() + samples.size() / 2;
    std::nth_element(samples.begin(), median, samples.end());
    level = std::min(static_cast<f64>(*median), LOUDEST);
  }
  if (kind == PictureKind::Photo) level *= PHOTO_SHARE;

  for (f32 &v : far) v = level * level * v * v;
  return {std::move(far), level / RANGE_TO_SPREAD};
}
