#include "direction.hpp"

#include <algorithm>
#include <cmath>

namespace {

constexpr std::size_t FEW_SAMPLES = 300, MORE_SAMPLES = 800;  // for a first look, and a better one
constexpr std::size_t FEWEST_SAMPLES = 12;
constexpr int MOST_SLICES = 96;
constexpr int ANGLES = 36, TILTS = 6;
constexpr int CENTERS = 4;  // to either side of the middle, a third of the extent apart
constexpr f64 FIRST_STRETCH = -.35;

Samples thin_out(const Samples &samples, std::size_t most) {
  if (samples.size() <= most) return samples;
  Samples few;
  few.reserve(most);
  for (std::size_t i = 0; i < most; i++) few.push_back(samples[i * samples.size() / most]);
  return few;
}

// The squared difference between every pixel and the mean of its slice.
class Slices {
 public:
  explicit Slices(int channels) : channels_(channels) {}

  // The mean of the slice that every sample is in.
  std::vector<Tint> means(const Samples &samples, const Direction &direction) {
    std::vector<Tint> means;
    if (difference(samples, direction) == 1e300) return means;
    means.reserve(samples.size());
    for (int slice : slice_) {
      Tint mean = sum_[slice];
      for (f64 &v : mean) v /= count_[slice];
      means.push_back(mean);
    }
    return means;
  }

  f64 difference(const Samples &samples, const Direction &direction) {
    place_.clear();
    const Placer place(direction);
    f64 low = 1e300, high = -1e300;
    for (const Sample &sample : samples) {
      place_.push_back(place(sample.at));
      low = std::min(low, place_.back());
      high = std::max(high, place_.back());
    }
    if (high - low < 1) return 1e300;
    const int slices = std::min<int>(MOST_SLICES, samples.size() / 6 + 1);
    count_.assign(slices, 0);
    sum_.assign(slices, Tint{});
    slice_.resize(samples.size());
    f64 total = 0;
    for (std::size_t i = 0; i < samples.size(); i++) {
      int slice = slice_[i] =
          std::min(static_cast<int>((place_[i] - low) / (high - low) * slices), slices - 1);
      count_[slice]++;
      for (int c = 0; c < channels_; c++) {
        f64 v = samples[i].tint[c];
        sum_[slice][c] += v;
        total += v * v;
      }
    }
    for (int i = 0; i < slices; i++) {
      if (!count_[i]) continue;
      for (int c = 0; c < channels_; c++) total -= sum_[i][c] * sum_[i][c] / count_[i];
    }
    return total;
  }

 private:
  int channels_;
  std::vector<f64> place_, count_;
  std::vector<Tint> sum_;
  std::vector<int> slice_;  // per sample
};

void improve(Direction &direction, const Samples &samples, f64 extent, Slices &slices) {
  constexpr int MOST_ROUNDS = 14;
  constexpr f64 SMALLER = .4;
  std::array<f64, 4> step = first_steps(direction.kind, extent);
  f64 least = slices.difference(samples, direction);
  for (int round = 0; round < MOST_ROUNDS; round++) {
    bool moved = false;
    for (int i = 0; i < direction.parameters(); i++) {
      for (int way : {-1, 1}) {
        Direction other = direction;
        other.value[i] += way * step[i];
        f64 difference = slices.difference(samples, other);
        if (difference >= least) continue;
        least = difference;
        direction = other;
        moved = true;
        break;
      }
    }
    if (moved) continue;
    for (f64 &v : step) v *= SMALLER;
  }
}

}  // namespace

Placer::Placer(const Direction &direction) : is_line_(direction.kind == Direction::Kind::Line) {
  const auto &value = direction.value;
  if (is_line_) {
    x_ = polar(value[0]);
    return;
  }
  const bool is_oval = direction.kind == Direction::Kind::Oval;
  const f64 stretch = is_oval ? std::exp(value[2]) : 1, shorter = std::min(stretch, 1 / stretch);
  const Point axis = polar(is_oval ? value[3] : 0), center = {value[0], value[1]};
  x_ = axis * (shorter / stretch);
  y_ = across(axis) * (shorter * stretch);
  offset_ = {-dot(x_, center), -dot(y_, center)};
}

std::array<f64, 4> first_steps(Direction::Kind kind, f64 extent) {
  if (kind == Direction::Kind::Line) return {.05};
  return {extent * .1, extent * .1, .1, .1};
}

std::vector<Tint> mean_along(const Samples &samples, const Direction &direction, int channels) {
  return Slices(channels).means(samples, direction);
}

std::vector<Direction> find_directions(const Samples &samples, int channels) {
  using Kind = Direction::Kind;
  std::vector<Direction> found;
  if (samples.size() < FEWEST_SAMPLES) return found;
  Point middle = {0, 0};
  for (const Sample &sample : samples) middle = middle + sample.at * (1. / samples.size());
  f64 extent = 1;
  for (const Sample &sample : samples) {
    const Point off = sample.at - middle;
    extent = std::max({extent, std::fabs(off.x), std::fabs(off.y)});
  }

  std::vector<Direction> lines, circles, ovals;
  for (int i = 0; i < ANGLES; i++) lines.push_back({Kind::Line, {M_PI * i / ANGLES}});
  for (int y = -CENTERS; y <= CENTERS; y++) {
    for (int x = -CENTERS; x <= CENTERS; x++) {
      const Point center = middle + Point{extent * x / 3, extent * y / 3};
      circles.push_back({Kind::Circle, {center.x, center.y}});
      for (int i = 0; i < TILTS; i++) {
        ovals.push_back({Kind::Oval, {center.x, center.y, FIRST_STRETCH, M_PI * i / TILTS}});
      }
    }
  }
  const Samples few = thin_out(samples, FEW_SAMPLES), more = thin_out(samples, MORE_SAMPLES);
  Slices slices(channels);
  for (const std::vector<Direction> &candidates : {lines, circles, ovals}) {
    f64 least = 1e300;
    const Direction *best = &candidates[0];
    for (const Direction &candidate : candidates) {
      f64 difference = slices.difference(few, candidate);
      if (difference >= least) continue;
      least = difference;
      best = &candidate;
    }
    Direction direction = *best;
    improve(direction, more, extent, slices);
    found.push_back(direction);
  }
  return found;
}
