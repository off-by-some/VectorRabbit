#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>
#include <utility>

#include "evidence.hpp"
#include "fills.hpp"

namespace {

constexpr std::size_t MOST_PER_REGION = 1200, MOST_SAMPLES = 4000, FEWEST_SAMPLES = 12;
constexpr int MOST_QUESTIONS = 600;  // for one picture
constexpr f64 SHARP = 1;             // pixels: the softness of an edge that is only antialiased

struct Plane {  // a color that changes evenly along x and y
  Point center = {0, 0};
  Tint mean = {}, per_x = {}, per_y = {};
};

struct Neighbor {
  i32 region;
  int length;   // of the border between them
  bool smooth;  // the color crosses that border the way it changes on either side
};

// Joins regions into gradients, one question at a time. A region is only ever joined to one that
// touches it, every join has to pay for itself, and there are only so many questions. So this stays
// quick on any picture, and whatever it does not get to stays the bands it was.
class Blender {
 public:
  Blender(const Regions &regions, const Mask &hidden, Size work_size, const Layers &picture,
          Size size)
      : hidden_(hidden),
        picture_(picture),
        size_(size),
        channels_(picture.opacity.empty() ? CHANNELS : CHANNELS + 1),
        count_(regions.count),
        label_(size.pixels()),
        pixels_(count_),
        neighbors_(count_),
        samples_(count_),
        flat_(count_),
        flat_error_(count_),
        planes_(count_),
        gradient_of_(count_, NONE),
        visited_(count_) {
    for (int y = 0; y < size.height; y++) {
      const int v = static_cast<int>((y + .5) * work_size.height / size.height);
      for (int x = 0; x < size.width; x++) {
        const int u = static_cast<int>((x + .5) * work_size.width / size.width);
        const i32 region = regions.label[work_size.at(u, v)];
        label_[size.at(x, y)] = region;
        pixels_[region]++;
      }
    }
    softness_ = measure_softness();
    margin_ = static_cast<int>(std::ceil(softness_ / 2));
    find_neighbors();
    take_samples();
  }

  void run() {
    std::vector<std::pair<i32, i32>> seeds;  // large ones first
    for (i32 i = 0; i < count_; i++) {
      if (samples_[i].size() >= FEWEST_SAMPLES && flat_error_[i] > 0) {
        seeds.push_back({-pixels_[i], i});
      }
    }
    std::sort(seeds.begin(), seeds.end());
    Mask tried(count_);
    for (const auto &[_, seed] : seeds) {
      if (questions_ >= MOST_QUESTIONS) break;
      if (gradient_of_[seed] != NONE) continue;
      if (!tried[seed]) {
        std::vector<i32> all = everything_smooth_from(seed);
        for (i32 i : all) tried[i] = 1;
        if (all.size() > 1 && join(all) && gradient_of_[seed] != NONE) continue;
      }
      if (!start_from(seed)) continue;
      grow(gradient_of_[seed]);
    }
    unite();
  }

  // Per region: the number of its gradient, or NONE.
  static constexpr i32 NONE = -1;
  const std::vector<i32> &gradient_of() const { return gradient_of_; }
  const Gradient &gradient(i32 i) const { return proofs_[i].gradient; }

 private:
  f64 tint(std::size_t p, int c) const {
    return c < CHANNELS ? picture_.image[p][c] : picture_.opacity[p] * 255;
  }

  // How many pixels an edge takes from one color to the next. Borders with a strong contrast are
  // edges whatever the regions beside them turn out to be. Across an edge of width w that goes from
  // 0 to 1, the sum of v * (1 - v) is w / 6.
  f64 measure_softness() const {
    constexpr int REACH = 7, BESIDE = 2;    // pixels to either side, the last of them in the clear
    constexpr f64 CONTRAST = 25, CALM = 4;  // levels
    constexpr std::size_t MOST = 4000, ENOUGH = 8;
    std::vector<f64> widths;
    for (int y = REACH; y + REACH < size_.height; y++) {
      for (int x = REACH; x + REACH < size_.width; x++) {
        const std::size_t p = size_.at(x, y);
        for (std::size_t stride : {std::size_t{1}, static_cast<std::size_t>(size_.width)}) {
          if (label_[p] == label_[p + stride]) continue;
          const std::size_t first = p - (REACH - 1) * stride, last = p + REACH * stride;
          int channel = 0;
          for (int c = 1; c < channels_; c++) {
            if (std::fabs(tint(last, c) - tint(first, c)) >
                std::fabs(tint(last, channel) - tint(first, channel))) {
              channel = c;
            }
          }
          const f64 low = tint(first, channel), step = tint(last, channel) - low;
          if (std::fabs(step) < CONTRAST ||
              std::fabs(tint(first + BESIDE * stride, channel) - low) > CALM ||
              std::fabs(tint(last - BESIDE * stride, channel) - low - step) > CALM) {
            continue;
          }
          f64 sum = 0;
          for (std::size_t q = first; q <= last; q += stride) {
            const f64 v = clamp((tint(q, channel) - low) / step, 0., 1.);
            sum += v * (1 - v);
          }
          // An edge at an angle looks wider than it is.
          const f64 dx = tint(p + 1, channel) - tint(p - 1, channel);
          const f64 dy = tint(p + size_.width, channel) - tint(p - size_.width, channel);
          const f64 slope = std::hypot(dx, dy);
          if (slope > 0) widths.push_back(6 * sum * std::fabs(stride == 1 ? dx : dy) / slope);
        }
      }
      if (widths.size() > MOST) break;
    }
    if (widths.size() < ENOUGH) return SHARP + SPARE;
    auto median = widths.begin() + widths.size() / 2;
    std::nth_element(widths.begin(), median, widths.end());
    return std::max(*median, SHARP) + SPARE;
  }
  static constexpr f64 SPARE = .75;  // an edge may also be a little softer than most

  void find_neighbors() {
    struct Meeting {
      int length = 0, smooth = 0;
    };
    std::unordered_map<std::int64_t, Meeting> meetings;
    for (int y = 0; y < size_.height; y++) {
      for (int x = 0; x < size_.width; x++) {
        for (bool down : {false, true}) {
          if (!size_.contains(x + !down, y + down)) continue;
          const std::size_t p = size_.at(x, y), q = size_.at(x + !down, y + down);
          const i32 a = label_[p], b = label_[q];
          if (a == b || hidden_[a] || hidden_[b]) continue;
          Meeting &meeting =
              meetings[static_cast<std::int64_t>(std::min(a, b)) * count_ + std::max(a, b)];
          meeting.length++;
          meeting.smooth += crosses_smoothly(x, y, down);
        }
      }
    }
    // The longest border first. The map has no order of its own that would always be the same.
    auto insert = [](std::vector<Neighbor> &around, const Neighbor &added) {
      auto comes_first = [](const Neighbor &a, const Neighbor &b) {
        return a.length != b.length ? a.length > b.length : a.region < b.region;
      };
      around.insert(std::upper_bound(around.begin(), around.end(), added, comes_first), added);
    };
    for (const auto &[pair, meeting] : meetings) {
      const i32 a = pair / count_, b = pair % count_;
      const bool smooth = meeting.smooth * 2 >= meeting.length;
      insert(neighbors_[a], {b, meeting.length, smooth});
      insert(neighbors_[b], {a, meeting.length, smooth});
    }
  }

  // Only decides what is worth asking about, so it may be careless.
  bool crosses_smoothly(int x, int y, bool down) const {
    constexpr int NEAR = 2, FAR = 4;
    constexpr f64 PART = .5, FAINT = 100;
    const std::size_t stride = down ? size_.width : 1;
    const std::size_t p = size_.at(x, y), q = p + stride;
    const int before = down ? y : x;
    const int after = down ? size_.height - 2 - y : size_.width - 2 - x;
    f64 off = 0, all = 0;
    for (int c = 0; c < channels_; c++) {
      const f64 a = tint(p - std::min(NEAR, before) * stride, c);
      const f64 b = tint(q + std::min(NEAR, after) * stride, c);
      const f64 across = b - a;
      const f64 beside = a - tint(p - std::min(FAR, before) * stride, c) +
                         tint(q + std::min(FAR, after) * stride, c) - b;
      off += (across - beside) * (across - beside);
      all += across * across;
    }
    return off <= PART * all + FAINT;
  }

  bool meet_smoothly(i32 a, i32 b) const {
    for (const Neighbor &neighbor : neighbors_[a]) {
      if (neighbor.region == b) return neighbor.smooth;
    }
    return false;
  }

  // Whether no edge blends into this pixel. Borders that may be smooth are no reason to leave it.
  bool is_clear(int x, int y) const {
    const i32 region = label_[size_.at(x, y)];
    for (int v = std::max(0, y - margin_); v <= std::min(size_.height - 1, y + margin_); v++) {
      for (int u = std::max(0, x - margin_); u <= std::min(size_.width - 1, x + margin_); u++) {
        const i32 other = label_[size_.at(u, v)];
        if (other != region && !meet_smoothly(region, other)) return false;
      }
    }
    return true;
  }

  void take_samples() {
    std::vector<i32> seen(count_);
    for (int y = 0; y < size_.height; y++) {
      for (int x = 0; x < size_.width; x++) {
        const std::size_t p = size_.at(x, y);
        const i32 region = label_[p];
        const i32 every = pixels_[region] / static_cast<i32>(MOST_PER_REGION) + 1;
        if (hidden_[region] || seen[region]++ % every || !is_clear(x, y)) continue;
        Sample sample{{x + .5, y + .5}, {}};
        for (int c = 0; c < channels_; c++) sample.tint[c] = tint(p, c);
        samples_[region].push_back(sample);
      }
    }
    std::vector<f32> values;
    for (i32 i = 0; i < count_; i++) {
      if (samples_[i].empty()) continue;
      planes_[i] = fit_plane(samples_[i]);
      for (int c = 0; c < channels_; c++) {
        values.clear();
        for (const Sample &sample : samples_[i]) values.push_back(sample.tint[c]);
        auto median = values.begin() + values.size() / 2;
        std::nth_element(values.begin(), median, values.end());
        flat_[i][c] = *median;
      }
      for (const Sample &sample : samples_[i]) flat_error_[i] += squared_error(sample, flat_[i]);
    }
  }

  f64 squared_error(const Sample &sample, const Tint &tint) const {
    f64 sum = 0;
    for (int c = 0; c < channels_; c++) {
      const f64 off = beyond_rounding(sample.tint[c] - tint[c]);
      sum += off * off;
    }
    return sum;
  }

  Tint tint_at(const Gradient &gradient, Point p) const {
    const Paint color = gradient.color_at(p);
    Tint tint = {color[0], color[1], color[2]};
    if (channels_ > CHANNELS) tint[CHANNELS] = gradient.opacity_at(p) * 255;
    return tint;
  }

  Tint tint_now(i32 region, Point p) const {
    const i32 own = gradient_of_[region];
    return own == NONE ? flat_[region] : tint_at(proofs_[own].gradient, p);
  }

  Tint own_gradient(i32 region, Point p) const {
    if (gradient_of_[region] != NONE) return tint_now(region, p);
    const Plane &plane = planes_[region];
    const Point off = p - plane.center;
    Tint tint;
    for (int c = 0; c < channels_; c++) {
      tint[c] = plane.mean[c] + off.x * plane.per_x[c] + off.y * plane.per_y[c];
    }
    return tint;
  }

  // The best gradient for one region alone, as in gradients.cpp.
  Plane fit_plane(const Samples &samples) const {
    Plane plane;
    const f64 count = std::max<f64>(samples.size(), 1);
    for (const Sample &sample : samples) {
      plane.center = plane.center + sample.at * (1 / count);
      for (int c = 0; c < channels_; c++) plane.mean[c] += sample.tint[c] / count;
    }
    f64 xx = 1, xy = 0, yy = 1;
    Tint x = {}, y = {};
    for (const Sample &sample : samples) {
      const Point off = sample.at - plane.center;
      xx += off.x * off.x;
      xy += off.x * off.y;
      yy += off.y * off.y;
      for (int c = 0; c < channels_; c++) {
        x[c] += off.x * (sample.tint[c] - plane.mean[c]);
        y[c] += off.y * (sample.tint[c] - plane.mean[c]);
      }
    }
    const f64 determinant = xx * yy - xy * xy;
    for (int c = 0; c < channels_; c++) {
      plane.per_x[c] = (yy * x[c] - xy * y[c]) / determinant;
      plane.per_y[c] = (xx * y[c] - xy * x[c]) / determinant;
    }
    return plane;
  }

  // Asks whether these regions are one gradient, unless it asked that before. It asks once more
  // when some of them have a gradient by now, whose direction is a better place to start from.
  // Regions that turn out better off without it are left out, and then the question is a new one.
  bool join(std::vector<i32> regions) {
    constexpr int MOST_ROUNDS = 4;
    for (int round = 0; round < MOST_ROUNDS && questions_ < MOST_QUESTIONS; round++) {
      std::sort(regions.begin(), regions.end());
      const bool knows_more = std::any_of(regions.begin(), regions.end(),
                                          [&](i32 region) { return gradient_of_[region] != NONE; });
      if (!asked_[knows_more].insert(regions).second) return false;
      Question question;
      std::size_t total = 0, i = 0;
      for (i32 region : regions) total += samples_[region].size();
      if (total < FEWEST_SAMPLES) return false;
      const std::size_t every = (total + MOST_SAMPLES - 1) / MOST_SAMPLES;
      World flat{{}, 0, true}, apart{{}, 0, false};
      std::vector<i32> had;
      for (i32 region : regions) {
        for (const Sample &sample : samples_[region]) {
          if (i++ % every) continue;
          question.samples.push_back(sample);
          const Tint now = tint_now(region, sample.at), own = own_gradient(region, sample.at);
          for (int c = 0; c < channels_; c++) {
            flat.left.push_back(beyond_rounding(sample.tint[c] - now[c]));
            apart.left.push_back(beyond_rounding(sample.tint[c] - own[c]));
          }
        }
        const i32 own = gradient_of_[region];
        if (own == NONE) {
          flat.parameters += channels_;
          apart.parameters += 1 + 2 * channels_;
        } else if (std::find(had.begin(), had.end(), own) == had.end()) {
          had.push_back(own);
          question.known.push_back(proofs_[own].direction);
          flat.parameters += proofs_[own].parameters;
          apart.parameters += proofs_[own].parameters;
        }
      }
      question.worlds = {std::move(flat), std::move(apart)};

      questions_++;
      std::optional<Proof> proof = prove_gradient(question, channels_, softness_);
      if (!proof) return false;
      std::vector<i32> fitting;
      for (i32 region : regions) {
        if (suits(*proof, region)) fitting.push_back(region);
      }
      if (fitting.size() < regions.size()) {
        regions = std::move(fitting);
        continue;
      }
      const i32 number = static_cast<i32>(proofs_.size());
      proofs_.push_back(*std::move(proof));
      for (i32 region : regions) gradient_of_[region] = number;
      for (i32 other : had) {
        std::erase_if(members_[other], [&](i32 region) { return gradient_of_[region] != other; });
      }
      take_along(number, regions);
      members_.push_back(std::move(regions));
      return true;
    }
    return false;
  }

  // Whether a region is as well off with a gradient as with a color of its own, which has to earn
  // what it costs.
  bool suits(const Proof &proof, i32 region) const {
    f64 error = 0;
    for (const Sample &sample : samples_[region]) {
      error += squared_error(sample, tint_at(proof.gradient, sample.at));
    }
    const f64 votes = ROUNDING * channels_ * pixels_[region] / proof.per_vote;
    return (error - flat_error_[region]) / proof.per_vote <
           channels_ * std::log(std::max(votes, 3.));
  }

  // What lies beside a gradient joins it when the gradient suits it as it is.
  void take_along(i32 number, std::vector<i32> &regions) {
    for (std::size_t i = 0; i < regions.size(); i++) {
      for (const Neighbor &neighbor : neighbors_[regions[i]]) {
        const i32 other = neighbor.region;
        if (gradient_of_[other] != NONE || samples_[other].empty() ||
            !suits(proofs_[number], other)) {
          continue;
        }
        gradient_of_[other] = number;
        regions.push_back(other);
      }
    }
  }

  std::vector<i32> everything_smooth_from(i32 seed) {
    std::vector<i32> all = {seed};
    visited_[seed] = 1;
    for (std::size_t i = 0; i < all.size(); i++) {
      for (const Neighbor &neighbor : neighbors_[all[i]]) {
        const i32 other = neighbor.region;
        if (!neighbor.smooth || visited_[other] || gradient_of_[other] != NONE ||
            samples_[other].empty()) {
          continue;
        }
        visited_[other] = 1;
        all.push_back(other);
      }
    }
    for (i32 i : all) visited_[i] = 0;
    return all;
  }

  bool start_from(i32 seed) {
    if (join({seed})) return true;
    for (const Neighbor &neighbor : neighbors_[seed]) {
      const i32 other = neighbor.region;
      if (!neighbor.smooth || gradient_of_[other] != NONE || samples_[other].empty()) continue;
      if (join({seed, other}) && gradient_of_[seed] != NONE) return true;
    }
    return false;
  }

  // Over the longest border first.
  void grow(i32 number) {
    Mask refused(count_);
    while (questions_ < MOST_QUESTIONS) {
      std::vector<i32> regions = members_[number];
      std::unordered_map<i32, int> shared;
      i32 next = NONE;
      int longest = 0;
      for (i32 region : regions) {
        for (const Neighbor &neighbor : neighbors_[region]) {
          const i32 other = neighbor.region;
          if (!neighbor.smooth || gradient_of_[other] == number || refused[other] ||
              samples_[other].empty()) {
            continue;
          }
          const int length = shared[other] += neighbor.length;
          if (length <= longest) continue;
          longest = length;
          next = other;
        }
      }
      if (next == NONE) return;
      refused[next] = 1;
      const std::vector<i32> more =
          gradient_of_[next] == NONE ? std::vector<i32>{next} : members_[gradient_of_[next]];
      const i32 first = regions[0];
      regions.insert(regions.end(), more.begin(), more.end());
      if (join(std::move(regions))) number = gradient_of_[first];
      if (number == NONE) return;
    }
  }

  // Two readings of what is really one gradient become one, which is new and has its turn later.
  void unite() {
    for (std::size_t a = 0; a < proofs_.size() && questions_ < MOST_QUESTIONS; a++) {
      std::vector<i32> beside;
      for (i32 region : members_[a]) {
        for (const Neighbor &neighbor : neighbors_[region]) {
          const i32 b = gradient_of_[neighbor.region];
          if (b != NONE && b != static_cast<i32>(a) &&
              std::find(beside.begin(), beside.end(), b) == beside.end()) {
            beside.push_back(b);
          }
        }
      }
      for (i32 b : beside) {
        std::vector<i32> both = members_[a];
        both.insert(both.end(), members_[b].begin(), members_[b].end());
        if (join(std::move(both))) break;
      }
    }
  }

  const Mask &hidden_;
  const Layers &picture_;
  const Size size_;
  const int channels_;
  const i32 count_;
  std::vector<i32> label_;   // per pixel of the picture
  std::vector<i32> pixels_;  // per region, as all below
  std::vector<std::vector<Neighbor>> neighbors_;
  std::vector<Samples> samples_;  // pixels that no edge blends into
  std::vector<Tint> flat_;        // the one color that fits best, and how badly it does
  std::vector<f64> flat_error_;
  std::vector<Plane> planes_;  // the gradient of its own that fits best
  std::vector<i32> gradient_of_;
  Mask visited_;
  std::vector<Proof> proofs_;
  std::vector<std::vector<i32>> members_;  // of every gradient; empty once others took all
  std::set<std::vector<i32>> asked_[2];    // without and with a gradient among them
  f64 softness_;
  int margin_;
  int questions_ = 0;
};

}  // namespace

Shading blend_bands(Segmentation &segmentation, const Layers &work, Size work_size,
                    const Layers &picture, Size size) {
  Blender blender(segmentation.regions, segmentation.hidden, work_size, picture, size);
  blender.run();

  const std::vector<i32> &gradient_of = blender.gradient_of();
  std::vector<i32> together(gradient_of.size());
  std::unordered_map<i32, i32> first;  // region of every gradient
  for (std::size_t i = 0; i < together.size(); i++) {
    const i32 region = static_cast<i32>(i), own = gradient_of[i];
    together[i] = own == Blender::NONE ? region : first.try_emplace(own, region).first->second;
  }
  if (first.empty()) return Shading(together.size());

  const std::vector<i32> before = segmentation.regions.label;
  join_regions(segmentation, together, work, work_size);
  const Scale scale{static_cast<f64>(work_size.width) / size.width,
                    static_cast<f64>(work_size.height) / size.height};
  Shading shading(segmentation.regions.count);
  for (std::size_t p = 0; p < before.size(); p++) {
    std::optional<Gradient> &gradient = shading[segmentation.regions.label[p]];
    if (gradient || gradient_of[before[p]] == Blender::NONE) continue;
    gradient = blender.gradient(gradient_of[before[p]]);
    gradient->from = scale(gradient->from);
    gradient->to = scale(gradient->to);
    gradient->width *= (scale.x + scale.y) / 2;
  }
  return shading;
}
