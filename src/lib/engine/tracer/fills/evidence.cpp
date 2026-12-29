#include "evidence.hpp"

#include <algorithm>
#include <cmath>

namespace {

constexpr int MOST_STOPS = 8, MOST_STEPS = 24, MOST_SLICES = 160;
constexpr std::size_t FEWER_SAMPLES = 800;  // to fit with, not to judge by

// ------------------------------------------------------------------------- votes

// Every place along a direction has one vote per channel, about itself. Pixels next to each other
// tend to be wrong together, because of compression, resizing or blur, so counting them all would
// make weak evidence look strong. It also keeps a few odd pixels from speaking for a whole page.
class Votes {
 public:
  Votes(const std::vector<f64> &places, int channels) : channels_(channels) {
    const auto [low, high] = std::minmax_element(places.begin(), places.end());
    const int most = clamp<int>(places.size() / 8, 2, 128);
    const f64 width = std::max(*high - *low, 1e-9) / most;
    bin_.reserve(places.size());
    pixels_.assign(most, 0);
    for (f64 place : places) {
      bin_.push_back(std::min(static_cast<int>((place - *low) / width), most - 1));
      pixels_[bin_.back()]++;
    }
    all_ = std::max(channels * (*high - *low), 8.);
    each_ = all_ / std::count_if(pixels_.begin(), pixels_.end(), [](f64 n) { return n > 0; });
  }

  // The Bayesian information criterion: lower is better. `unavoidable` is the squared error of a
  // channel that every explanation leaves, so it says nothing about which of them is right.
  f64 cost(const Leftovers &left, int parameters, f64 unavoidable) const {
    std::vector<f64> error(pixels_.size());
    for (std::size_t i = 0; i < left.size(); i++) {
      error[bin_[i / channels_]] += static_cast<f64>(left[i]) * left[i];
    }
    f64 sum = 0;
    for (std::size_t i = 0; i < error.size(); i++) {
      if (!pixels_[i]) continue;
      const f64 mean = error[i] / (pixels_[i] * channels_);
      sum += std::log(std::max(mean - unavoidable, 0.) + ROUNDING);
    }
    return each_ * sum + price(parameters);
  }
  f64 all() const { return all_; }
  f64 price(int parameters) const { return parameters * std::log(all_); }
  // The least that anything could cost with this many parameters.
  f64 least(int parameters) const { return all_ * std::log(ROUNDING) + price(parameters); }
  // One number for the whole, to compare directions with.
  f64 overall(const Leftovers &left, int parameters, f64 unavoidable) const {
    return all_ * std::log(std::max(mean_square(left) - unavoidable, 0.) + ROUNDING) +
           price(parameters);
  }

  static f64 mean_square(const Leftovers &left) {
    f64 sum = 0;
    for (f32 v : left) sum += static_cast<f64>(v) * v;
    return sum / left.size();
  }

 private:
  int channels_;
  std::vector<int> bin_;     // per sample
  std::vector<f64> pixels_;  // per place
  f64 each_, all_;
};

// ------------------------------------------------------------------------- profiles

// How the color changes along a direction: from stop to stop, or in steps.
struct Profile {
  enum class Kind { Stops, Steps };
  Kind kind;
  std::vector<f64> places;  // of the stops, or of the edges between the steps
  f64 softness = 1;         // of those edges

  std::size_t colors() const { return places.size() + (kind == Kind::Steps); }

  // Calls visit(color, weight) for the colors that are mixed at a place.
  template <class Visit>
  void each_weight(f64 at, Visit visit) const {
    if (kind == Kind::Stops) {
      std::size_t next = 1;
      while (next + 1 < places.size() && at > places[next]) next++;
      const f64 width = std::max(places[next] - places[next - 1], 1e-9);
      const f64 part = clamp((at - places[next - 1]) / width, 0., 1.);
      if (part < 1) visit(next - 1, 1 - part);
      if (part > 0) visit(next, part);
      return;
    }
    std::size_t i =
        std::upper_bound(places.begin(), places.end(), at - softness / 2) - places.begin();
    f64 before = 1;  // how much of the edge before this step was crossed
    for (; i < places.size(); i++) {
      const f64 crossed = clamp((at - places[i]) / softness + .5, 0., 1.);
      if (before > crossed) visit(i, before - crossed);
      before = crossed;
      if (!crossed) return;
    }
    if (before > 0) visit(places.size(), before);
  }
};

// Finds the colors that go with a direction and a profile, by least squares. A few slices stand for
// all the samples, because what matters is only how far along each of them is.
class Fitter {
 public:
  Fitter(const Samples &samples, int channels)
      : samples_(samples), channels_(channels), place_(samples.size()) {
    for (const Sample &sample : samples) {
      for (int c = 0; c < channels; c++) squared_ += sample.tint[c] * sample.tint[c];
    }
  }

  void place_along(const Direction &direction) {
    const Placer place(direction);
    low_ = 1e300;
    high_ = -1e300;
    for (std::size_t i = 0; i < samples_.size(); i++) {
      place_[i] = place(samples_[i].at);
      low_ = std::min(low_, place_[i]);
      high_ = std::max(high_, place_[i]);
    }
    slices_.assign(MOST_SLICES, Slice{});
    const f64 per_place = MOST_SLICES / std::max(high_ - low_, 1e-9);
    for (std::size_t i = 0; i < samples_.size(); i++) {
      const int slice = static_cast<int>((place_[i] - low_) * per_place);
      Slice &into = slices_[std::min(slice, MOST_SLICES - 1)];
      into.count++;
      into.place += place_[i];
      for (int c = 0; c < channels_; c++) into.sum[c] += samples_[i].tint[c];
    }
    std::erase_if(slices_, [](const Slice &slice) { return !slice.count; });
    for (Slice &slice : slices_) slice.place /= slice.count;
  }
  const std::vector<f64> &places() const { return place_; }
  f64 low() const { return low_; }
  f64 high() const { return high_; }

  // The first and the last stop are where the samples end: what lies beyond is nothing to go by.
  void pin(Profile &profile) const {
    if (profile.kind != Profile::Kind::Stops) return;
    profile.places.front() = low_;
    profile.places.back() = high_;
  }

  // Returns the squared error.
  f64 fit(const Profile &profile, std::vector<Tint> &colors) {
    const std::size_t n = profile.colors();
    matrix_.assign(n * n, 0);
    colors.assign(n, Tint{});
    f64 error = squared_;
    for (const Slice &slice : slices_) {
      std::size_t used[MOST_STEPS + 1];
      f64 weight[MOST_STEPS + 1];
      int count = 0;
      profile.each_weight(slice.place, [&](std::size_t color, f64 w) {
        used[count] = color;
        weight[count++] = w;
      });
      for (int a = 0; a < count; a++) {
        for (int b = 0; b <= a; b++) {
          matrix_[std::max(used[a], used[b]) * n + std::min(used[a], used[b])] +=
              weight[a] * weight[b] * slice.count;
        }
        for (int c = 0; c < channels_; c++) colors[used[a]][c] += weight[a] * slice.sum[c];
      }
    }
    // Cholesky. Every color leans a hair towards nothing, so one without pixels stays solvable.
    right_ = colors;
    for (std::size_t j = 0; j < n; j++) {
      matrix_[j * n + j] += 1e-6;
      for (std::size_t k = 0; k < j; k++) {
        matrix_[j * n + j] -= matrix_[j * n + k] * matrix_[j * n + k];
      }
      const f64 root = matrix_[j * n + j] = std::sqrt(std::max(matrix_[j * n + j], 1e-12));
      for (std::size_t i = j + 1; i < n; i++) {
        for (std::size_t k = 0; k < j; k++) {
          matrix_[i * n + j] -= matrix_[i * n + k] * matrix_[j * n + k];
        }
        matrix_[i * n + j] /= root;
      }
    }
    for (int c = 0; c < channels_; c++) {
      for (std::size_t i = 0; i < n; i++) {
        for (std::size_t k = 0; k < i; k++) colors[i][c] -= matrix_[i * n + k] * colors[k][c];
        colors[i][c] /= matrix_[i * n + i];
      }
      for (std::size_t i = n; i-- > 0;) {
        for (std::size_t k = i + 1; k < n; k++) colors[i][c] -= matrix_[k * n + i] * colors[k][c];
        colors[i][c] /= matrix_[i * n + i];
        error -= colors[i][c] * right_[i][c];
      }
    }
    return error;
  }

  Leftovers left_over(const Profile &profile, const std::vector<Tint> &colors) const {
    Leftovers left(samples_.size() * channels_);
    for (std::size_t i = 0; i < samples_.size(); i++) {
      Tint mix = {};
      profile.each_weight(place_[i], [&](std::size_t color, f64 w) {
        for (int c = 0; c < channels_; c++) mix[c] += w * colors[color][c];
      });
      for (int c = 0; c < channels_; c++) {
        left[i * channels_ + c] = beyond_rounding(samples_[i].tint[c] - mix[c]);
      }
    }
    return left;
  }

 private:
  const Samples &samples_;
  const int channels_;
  struct Slice {
    f64 count = 0, place = 0;
    Tint sum = {};
  };
  f64 squared_ = 0;  // the sum of all tints, squared
  std::vector<f64> place_, matrix_;
  f64 low_ = 0, high_ = 0;
  std::vector<Slice> slices_;
  std::vector<Tint> right_;
};

// Moves the direction and everything along it to where they explain most. `closest` is how near
// places may come to each other, and `softest` how soft an edge may be.
void improve(Direction &direction, Profile &profile, Fitter &fitter, f64 extent, f64 closest,
             f64 softest, int rounds) {
  constexpr f64 SMALLER = .4;
  std::vector<Tint> colors;
  fitter.place_along(direction);
  fitter.pin(profile);
  f64 least = fitter.fit(profile, colors);
  std::array<f64, 4> turn = first_steps(direction.kind, extent);
  for (f64 &v : turn) v *= .1;
  f64 slide = profile.kind == Profile::Kind::Steps ? .5 : extent / 16;
  for (int round = 0; round < rounds; round++) {
    bool moved = false;
    const std::size_t pinned = profile.kind == Profile::Kind::Stops;
    for (std::size_t i = pinned; i + pinned < profile.places.size(); i++) {
      for (int way : {-1, 1}) {
        Profile other = profile;
        other.places[i] += way * slide;
        if (i && other.places[i] < other.places[i - 1] + closest) continue;
        if (i + 1 < other.places.size() && other.places[i] > other.places[i + 1] - closest) {
          continue;
        }
        const f64 error = fitter.fit(other, colors);
        if (error >= least) continue;
        least = error;
        profile = other;
        moved = true;
        break;
      }
    }
    if (profile.kind == Profile::Kind::Steps) {
      for (f64 way : {.8, 1.25}) {
        Profile other = profile;
        other.softness = clamp(profile.softness * way, 1., softest);
        if (other.softness == profile.softness) continue;
        const f64 error = fitter.fit(other, colors);
        if (error >= least) continue;
        least = error;
        profile = other;
        moved = true;
      }
    }
    for (int i = 0; i < direction.parameters(); i++) {
      for (int way : {-1, 1}) {
        Direction other = direction;
        other.value[i] += way * turn[i];
        fitter.place_along(other);
        Profile along = profile;
        fitter.pin(along);
        if (!std::is_sorted(along.places.begin(), along.places.end())) continue;
        const f64 error = fitter.fit(along, colors);
        if (error >= least) continue;
        least = error;
        direction = other;
        profile = along;
        moved = true;
        break;
      }
    }
    fitter.place_along(direction);
    if (moved) continue;
    slide *= SMALLER;
    for (f64 &v : turn) v *= SMALLER;
  }
}

// ------------------------------------------------------------------------- both sides

struct Ramp {
  Direction direction;
  Profile profile;
  std::vector<Tint> colors = {};
  int parameters = 0;
  Leftovers left = {};
  f64 cost = 1e300;
};

class RampFitter {
 public:
  RampFitter(const Samples &samples, const Samples &fewer, int channels, f64 extent, f64 softness,
             f64 unavoidable)
      : channels_(channels),
        extent_(extent),
        softness_(softness),
        unavoidable_(unavoidable),
        all_(samples, channels),
        some_(fewer, channels) {}

  // Adds stops where they help most, for as long as they earn what they cost.
  Ramp fit(const Direction &start, const Votes &votes) {
    constexpr int MOST_WORSE = 2;
    some_.place_along(start);
    Ramp ramp{start, {Profile::Kind::Stops, {some_.low(), some_.high()}}}, best;
    for (int worse = 0; worse < MOST_WORSE && ramp.profile.places.size() <= MOST_STOPS;) {
      settle(ramp, votes);
      if (ramp.cost < best.cost) {
        best = ramp;
        worse = 0;
      } else {
        worse++;
      }
      if (!add_stop(ramp)) break;
    }
    return best;
  }

  // The direction kept improving while stops were added, so the first ones may no longer be needed.
  void drop_stops(Ramp &ramp, const Votes &votes) {
    while (ramp.profile.places.size() > 2) {
      some_.place_along(ramp.direction);
      Ramp shorter = ramp;
      f64 least = 1e300;
      for (std::size_t i = 1; i + 1 < ramp.profile.places.size(); i++) {
        Profile other = ramp.profile;
        other.places.erase(other.places.begin() + i);
        some_.pin(other);
        const f64 error = some_.fit(other, shorter.colors);
        if (error >= least) continue;
        least = error;
        shorter.profile = std::move(other);
      }
      settle(shorter, votes);
      if (shorter.cost > ramp.cost) return;
      ramp = std::move(shorter);
    }
  }

 private:
  void settle(Ramp &ramp, const Votes &votes) {
    improve(ramp.direction, ramp.profile, some_, extent_, softness_, 0, 8);
    all_.place_along(ramp.direction);
    all_.pin(ramp.profile);
    all_.fit(ramp.profile, ramp.colors);
    const int stops = static_cast<int>(ramp.colors.size());
    ramp.parameters = ramp.direction.parameters() + stops * (1 + channels_);
    ramp.left = all_.left_over(ramp.profile, ramp.colors);
    ramp.cost = votes.cost(ramp.left, ramp.parameters, unavoidable_);
  }

  bool add_stop(Ramp &ramp) {
    constexpr int PLACES = 16;
    some_.place_along(ramp.direction);
    some_.pin(ramp.profile);
    const Profile before = ramp.profile;
    f64 least = 1e300;
    for (int i = 1; i < PLACES; i++) {
      const f64 place = some_.low() + (some_.high() - some_.low()) * i / PLACES;
      Profile other = before;
      auto after = std::upper_bound(other.places.begin(), other.places.end(), place);
      if (after == other.places.end() || *after - place < softness_ ||
          place - *(after - 1) < softness_) {
        continue;
      }
      other.places.insert(after, place);
      const f64 error = some_.fit(other, ramp.colors);
      if (error >= least) continue;
      least = error;
      ramp.profile = std::move(other);
    }
    return least < 1e300;
  }

  const int channels_;
  const f64 extent_, softness_, unavoidable_;
  Fitter all_, some_;
};

bool look_different(const Tint &a, const Tint &b, int channels) {
  auto lab = [](const Tint &tint) {
    return to_lab(
        Rgb{{static_cast<f32>(tint[0]), static_cast<f32>(tint[1]), static_cast<f32>(tint[2])}});
  };
  if (squared_distance(lab(a), lab(b)) >= JUST_NOTICEABLE * JUST_NOTICEABLE) return true;
  // From solid to see-through is as much as from black to white.
  return channels > CHANNELS && std::fabs(a[CHANNELS] - b[CHANNELS]) * 100 / 255 >= JUST_NOTICEABLE;
}

// Flat steps that nobody can see are no reason against a gradient, which looks the same.
bool are_visible_steps(const std::vector<Tint> &colors, int channels) {
  for (std::size_t i = 1; i < colors.size(); i++) {
    if (!look_different(colors[i], colors[i - 1], channels)) return false;
  }
  return true;
}

// And a gradient that nobody can see is not worth having.
bool is_visible_change(const std::vector<Tint> &colors, int channels) {
  for (std::size_t i = 0; i < colors.size(); i++) {
    for (std::size_t j = 0; j < i; j++) {
      if (look_different(colors[i], colors[j], channels)) return true;
    }
  }
  return false;
}

// Flat steps along a direction. For every number of steps the best places come from dynamic
// programming over slices, and the most promising of those then move into place.
class Stairs {
 public:
  Stairs(const Samples &samples, const Samples &fewer, int channels, f64 extent, f64 softness,
         f64 unavoidable)
      : samples_(samples),
        channels_(channels),
        extent_(extent),
        softness_(softness),
        unavoidable_(unavoidable),
        all_(samples, channels),
        some_(fewer, channels) {}

  // Whether any steps along this direction cost no more than `enough`, with these votes.
  bool can_explain(const Direction &direction, const Votes &votes, f64 enough) {
    struct Start {
      f64 cost;
      Profile profile;
    };
    std::vector<Start> starts;
    std::vector<Tint> colors;
    auto cost = [&](const Profile &profile) {
      all_.fit(profile, colors);
      if (!are_visible_steps(colors, channels_)) return 1e300;
      const int steps = static_cast<int>(colors.size());
      return votes.cost(all_.left_over(profile, colors),
                        direction.parameters() + steps * (1 + channels_) - 1, unavoidable_);
    };
    all_.place_along(direction);
    for (std::vector<f64> &edges : best_edges()) {
      Start best{1e300, {}};
      for (f64 soft : {1., softness_}) {
        Profile profile{Profile::Kind::Steps, edges, soft};
        const f64 needed = cost(profile);
        if (needed <= enough) return true;
        if (needed < best.cost) best = {needed, std::move(profile)};
      }
      if (best.cost < 1e300) starts.push_back(std::move(best));
    }
    constexpr int MOST_STARTS = 2;
    for (int i = 0; i < MOST_STARTS && !starts.empty(); i++) {
      auto best = std::min_element(starts.begin(), starts.end(),
                                   [](const Start &a, const Start &b) { return a.cost < b.cost; });
      Start start = std::move(*best);
      starts.erase(best);
      Direction moved = direction;
      improve(moved, start.profile, some_, extent_, .5, softness_, 8);
      all_.place_along(moved);
      if (cost(start.profile) <= enough) return true;
    }
    return false;
  }

 private:
  // For 1, 2, 3... steps, where the edges between them go.
  std::vector<std::vector<f64>> best_edges() const {
    const std::vector<f64> &places = all_.places();
    const f64 low = all_.low(), high = all_.high();
    const int slices = clamp(static_cast<int>(high - low), 2, MOST_SLICES);
    const f64 width = (high - low) / slices;
    std::vector<f64> count(slices + 1);  // both are running sums
    std::vector<Tint> sum(slices + 1);
    for (std::size_t i = 0; i < places.size(); i++) {
      int slice = std::min(static_cast<int>((places[i] - low) / width), slices - 1) + 1;
      count[slice]++;
      for (int c = 0; c < channels_; c++) sum[slice][c] += samples_[i].tint[c];
    }
    for (int i = 0; i < slices; i++) {
      count[i + 1] += count[i];
      for (int c = 0; c < channels_; c++) sum[i + 1][c] += sum[i][c];
    }
    // What one color for all slices from a to b saves.
    auto saved = [&](int a, int b) {
      const f64 n = count[b] - count[a];
      f64 squared = 0;
      for (int c = 0; c < channels_; c++) {
        squared += (sum[b][c] - sum[a][c]) * (sum[b][c] - sum[a][c]);
      }
      return n > 0 ? squared / n : 0;
    };
    const int most = std::min(MOST_STEPS, slices);
    std::vector<f64> save((slices + 1) * (slices + 1));
    for (int a = 0; a < slices; a++) {
      for (int b = a + 1; b <= slices; b++) save[a * (slices + 1) + b] = saved(a, b);
    }
    std::vector<std::vector<f64>> edges;
    std::vector<std::vector<int>> from;
    std::vector<f64> best(slices + 1, -1e300), next;
    best[0] = 0;
    for (int steps = 1; steps <= most; steps++) {
      next.assign(slices + 1, -1e300);
      from.emplace_back(slices + 1);
      for (int a = steps - 1; a < slices; a++) {
        if (best[a] < -1e299) continue;
        for (int b = a + 1; b <= slices; b++) {
          const f64 total = best[a] + save[a * (slices + 1) + b];
          if (total <= next[b]) continue;
          next[b] = total;
          from.back()[b] = a;
        }
      }
      std::swap(best, next);
      std::vector<f64> between;
      for (int i = steps - 1, at = slices; i > 0; i--) {
        at = from[i][at];
        between.push_back(low + at * width);
      }
      edges.emplace_back(between.rbegin(), between.rend());
    }
    return edges;
  }

  const Samples &samples_;
  const int channels_;
  const f64 extent_, softness_, unavoidable_;
  Fitter all_, some_;
};

Gradient to_gradient(const Ramp &ramp, const Samples &samples, int channels) {
  const Direction &direction = ramp.direction;
  const std::vector<f64> &places = ramp.profile.places;
  const auto &value = direction.value;
  Gradient gradient;
  f64 low = 0;
  const f64 high = places.back();
  if (direction.kind == Direction::Kind::Line) {
    Point middle = {0, 0};
    for (const Sample &sample : samples) middle = middle + sample.at * (1. / samples.size());
    const Point axis = polar(value[0]);
    low = places.front();
    gradient.from = middle + axis * (low - dot(middle, axis));
    gradient.to = middle + axis * (high - dot(middle, axis));
  } else {
    const bool is_oval = direction.kind == Direction::Kind::Oval;
    const f64 stretch = is_oval ? std::exp(value[2]) : 1, shorter = std::min(stretch, 1 / stretch);
    gradient.kind = Gradient::Kind::Round;
    gradient.from = {value[0], value[1]};
    gradient.to = gradient.from + polar(is_oval ? value[3] : 0) * (high * stretch / shorter);
    gradient.width = high / stretch / shorter;
  }
  for (std::size_t i = 0; i < places.size(); i++) {
    auto level = [&](int c) {
      return clamp(static_cast<int>(std::lround(ramp.colors[i][c])), 0, 255);
    };
    GradientStop stop{(places[i] - low) / (high - low), {{level(0), level(1), level(2)}}};
    if (channels > CHANNELS) stop.opacity = clamp(ramp.colors[i][CHANNELS] / 255, 0., 1.);
    gradient.stops.push_back(stop);
  }
  return gradient;
}

}  // namespace

f32 beyond_rounding(f64 off) {
  constexpr f64 HALF = .5;
  return off > HALF ? off - HALF : off < -HALF ? off + HALF : 0;
}

std::optional<Proof> prove_gradient(const Question &question, int channels, f64 softness) {
  const Samples &samples = question.samples;
  Point low = samples[0].at, high = low;
  for (const Sample &sample : samples) {
    low = {std::min(low.x, sample.at.x), std::min(low.y, sample.at.y)};
    high = {std::max(high.x, sample.at.x), std::max(high.y, sample.at.y)};
  }
  const f64 extent = std::max({high.x - low.x, high.y - low.y, 2.}) / 2;

  // The most that a gradient could save, over the longest way there is through these samples.
  for (const World &world : question.worlds) {
    const f64 votes = std::max(channels * 2 * std::hypot(extent, extent), 8.);
    const f64 most = votes * std::log(Votes::mean_square(world.left) / ROUNDING + 1);
    const int more = 1 + 2 * (1 + channels) - world.parameters;
    if (most < more * std::log(votes) + (world.is_flat ? CLEAR_WIN : 0)) return {};
  }

  std::vector<Direction> directions = find_directions(samples, channels);
  directions.insert(directions.end(), question.known.begin(), question.known.end());

  // No change of color along a direction can explain more than the mean of every place does. What
  // is left of the best of those is noise.
  f64 unavoidable = 1e300;
  for (const World &world : question.worlds) {
    unavoidable = std::min(unavoidable, Votes::mean_square(world.left));
  }
  for (const Direction &direction : directions) {
    const std::vector<Tint> means = mean_along(samples, direction, channels);
    if (means.empty()) continue;
    f64 sum = 0;
    for (std::size_t i = 0; i < samples.size(); i++) {
      for (int c = 0; c < channels; c++) {
        const f64 off = beyond_rounding(samples[i].tint[c] - means[i][c]);
        sum += off * off;
      }
    }
    unavoidable = std::min(unavoidable, sum / (samples.size() * channels));
  }

  Samples fewer;
  const std::size_t every = samples.size() / FEWER_SAMPLES + 1;
  for (std::size_t i = 0; i < samples.size(); i += every) fewer.push_back(samples[i]);

  Fitter fitter(samples, channels);
  RampFitter ramps(samples, fewer, channels, extent, softness, unavoidable);
  std::optional<Ramp> best;
  f64 least = 1e300;
  for (const Direction &direction : directions) {
    fitter.place_along(direction);
    if (fitter.high() - fitter.low() < 2 * softness) continue;
    const Votes votes(fitter.places(), channels);
    // Even a perfect gradient would lose.
    const int fewest = direction.parameters() + 2 * (1 + channels);
    const bool hopeless =
        std::any_of(question.worlds.begin(), question.worlds.end(), [&](const World &world) {
          return votes.cost(world.left, world.parameters, unavoidable) <
                 votes.least(fewest) + (world.is_flat ? CLEAR_WIN : 0);
        });
    if (hopeless) continue;
    Ramp ramp = ramps.fit(direction, votes);
    const f64 cost = votes.overall(ramp.left, ramp.parameters, unavoidable);
    if (cost >= least) continue;
    least = cost;
    best = std::move(ramp);
  }
  if (!best) return {};
  fitter.place_along(best->direction);
  const Votes own_votes(fitter.places(), channels);
  best->cost = own_votes.cost(best->left, best->parameters, unavoidable);
  ramps.drop_stops(*best, own_votes);
  if (!is_visible_change(best->colors, channels)) return {};
  for (const World &world : question.worlds) {
    const f64 lead = own_votes.cost(world.left, world.parameters, unavoidable) - best->cost;
    if (lead < (world.is_flat ? CLEAR_WIN : 0)) return {};
  }
  Stairs stairs(samples, fewer, channels, extent, softness, unavoidable);
  if (stairs.can_explain(best->direction, own_votes, best->cost + CLEAR_WIN)) return {};

  const f64 noise = std::max(Votes::mean_square(best->left) - unavoidable, 0.) + ROUNDING;
  return Proof{to_gradient(*best, samples, channels), best->direction, best->parameters,
               noise * samples.size() * channels / own_votes.all()};
}
