#include "regions.hpp"

#include <cstring>
#include <numeric>
#include <utility>

#include "progress.hpp"

namespace {

constexpr i32 UNLABELED = -1;

// Half the width of each row of a disc of radius 4 and 2.
constexpr int WIDE_DISC[] = {1, 2, 3, 4, 4, 4, 3, 2, 1};
constexpr int SMALL_DISC[] = {1, 2, 2, 2, 1};

// Where shapes meet in a drawing, a faint pixel often shines through. Enlarging blurs those away,
// but otherwise the tinier a shape is, the stronger it must be: a star stays, a leak does not.
// In pixels of border.
constexpr f64 SPECK_PRICE = 60;

template <class Visit>
void each_neighbor(Size size, int x, int y, Visit visit) {
  std::size_t p = size.at(x, y);
  if (x + 1 < size.width) visit(p + 1);
  if (y + 1 < size.height) visit(p + size.width);
  if (x) visit(p - 1);
  if (y) visit(p - size.width);
}

// ------------------------------------------------------------- what a color difference proves

// A difference counts in full once it is this many times louder than the noise.
constexpr f32 CLEARLY_LOUDER = 6 * 6;

// How much a pixel has a say in the color of its region. A quiet one has all of it.
f32 say(f32 loudness) { return 1 / (1 + loudness); }

// How much of a squared color difference no noise could explain, 0 to 1.
f32 beyond_noise(f32 difference, f32 loudness) {
  f32 part = difference / (difference + CLEARLY_LOUDER * loudness + 1e-9f);
  part *= part;
  return part * part;
}

// What the difference of one pixel proves. Many pixels together can prove a faint shape, a few
// only a strong one.
f32 proof(f32 difference, f32 loudness) {
  return difference * std::max(say(loudness), beyond_noise(difference, loudness));
}

bool one_per_pixel(const Regions &regions) {
  return static_cast<std::size_t>(regions.count) == regions.label.size();
}

// ------------------------------------------------------------------------------- merging

// Sorts borders by their first region, then adds up those between the same two: linear time.
void combine_duplicates(Borders &borders, i32 regions) {
  auto &[first, second, length] = borders;
  std::vector<i32> start(regions + 1);
  for (std::size_t i = 0; i < first.size(); i++) {
    if (first[i] > second[i]) std::swap(first[i], second[i]);
    start[first[i] + 1]++;
  }
  for (i32 i = 0; i < regions; i++) start[i + 1] += start[i];

  std::vector<i32> sorted_second(first.size()), sorted_length(first.size());
  {
    std::vector<i32> next(start.begin(), start.end() - 1);
    for (std::size_t i = 0; i < first.size(); i++) {
      i32 at = next[first[i]]++;
      sorted_second[at] = second[i];
      sorted_length[at] = length[i];
    }
  }

  std::vector<i32> written(regions, -1);  // where the last border with this second region went
  std::size_t count = 0;
  for (i32 i = 0; i < regions; i++) {
    i32 own_start = static_cast<i32>(count);
    for (i32 at = start[i]; at < start[i + 1]; at++) {
      i32 other = sorted_second[at];
      if (written[other] >= own_start) {
        length[written[other]] += sorted_length[at];
        continue;
      }
      written[other] = static_cast<i32>(count);
      first[count] = i;
      second[count] = other;
      length[count] = sorted_length[at];
      count++;
    }
  }
  first.resize(count);
  second.resize(count);
  length.resize(count);
}

// Per region: how much say its pixels have together, and how loud they are on average.
struct Voices {
  std::vector<f32> say, loudness;
};

Voices hear(const Evidence &evidence, const Regions &regions) {
  const std::vector<f32> &loudness = evidence.loudness;
  if (one_per_pixel(regions)) {
    Voices voices{loudness, loudness};
    for (f32 &v : voices.say) v = say(v);
    return voices;
  }
  std::vector<f64> total_say(regions.count), total_loudness(regions.count), pixels(regions.count);
  for (std::size_t p = 0; p < loudness.size(); p++) {
    i32 region = regions.label[p];
    total_say[region] += say(loudness[p]);
    total_loudness[region] += loudness[p];
    pixels[region]++;
  }
  Voices voices{{total_say.begin(), total_say.end()}, std::vector<f32>(regions.count)};
  for (i32 i = 0; i < regions.count; i++) {
    voices.loudness[i] = total_loudness[i] / std::max(pixels[i], 1.);
  }
  return voices;
}

enum class Patience {
  UntilSlow,   // stop at a price once merging slows down: the next price goes on from there
  UntilDone,   // crumbs around one big shape merge one at a time, so the last pass waits for them
};

struct MergePlan {
  std::vector<f64> prices;
  f64 last_price;  // what those lead up to, here or in a later plan
  f64 progress_from, progress_to;
  Patience patience = Patience::UntilSlow;
  // Not before the last pass, because at first every region is one pixel.
  f64 speck_price = 0;
  f64 unseen = 0;  // neighbors that differ by less, squared, merge at any size
};

constexpr int MOST_PASSES = 60;       // at one price, when not waiting until it is done
constexpr f64 SLOW_PART = 0.01;       // merging is slow when fewer than this part of the regions do

// Lowers the sum of squared color errors and border prices, by merging pairs of regions that are
// each other's best partner.
void merge_regions(const Evidence &evidence, Regions &regions, const MergePlan &plan) {
  Borders borders = find_borders(evidence.size, regions);
  std::vector<f32> area = region_means(regions, evidence.lab).area;
  std::vector<Lab> color = quiet_colors(evidence, regions);
  std::vector<Rgb> grained;
  if (evidence.grain) grained = region_means(regions, evidence.grained).color;
  Voices voices = hear(evidence, regions);
  i32 count = regions.count;
  std::vector<i32> merged_into(count);
  std::iota(merged_into.begin(), merged_into.end(), 0);

  std::vector<i32> partner, renumbered;
  std::vector<f32> least;  // the cost of merging with the partner, as a part of what it saves

  auto find_partners = [&](f64 price) {
    partner.assign(count, -1);
    least.assign(count, 1.f);
    const f32 per_price = 1 / price;
    const f32 per_grain_price =
        evidence.grain ? plan.last_price / (price * evidence.grain.price) : 0;
    auto offer = [&](i32 to, i32 other, f32 cost) {
      // Between equals the closest number wins, so that both sides make the same choice.
      bool closer = cost == least[to] && partner[to] >= 0 && (other ^ to) < (partner[to] ^ to);
      if (cost < least[to] || closer) {
        least[to] = cost;
        partner[to] = other;
      }
    };
    for (std::size_t q = 0; q < borders.first.size(); q++) {
      i32 i = borders.first[q], j = borders.second[q];
      f32 difference = squared_distance(color[i], color[j]);
      f32 a = area[i], b = area[j], say_a = voices.say[i], say_b = voices.say[j];
      f32 loudness = (b * voices.loudness[i] + a * voices.loudness[j]) / (a + b);
      f32 weight = std::max(a * b / (a + b) * beyond_noise(difference, loudness),
                            say_a * say_b / (say_a + say_b));
      f32 region_price = REGION_PRICE + plan.speck_price / std::min(a, b);
      f32 cost = difference * weight * per_price / (borders.length[q] + region_price);
      // Whatever the eye makes of it, what grain could have done alone is no shape.
      if (evidence.grain) {
        f32 grain_cost = squared_distance(grained[i], grained[j]) * a * b / (a + b) *
                         per_grain_price / (borders.length[q] + REGION_PRICE);
        cost = std::min(cost, grain_cost);
      }
      // The most alike go first, so that a slow gradient is not swallowed step by step.
      if (difference < plan.unseen) cost = std::min(cost, difference / static_cast<f32>(plan.unseen));
      offer(i, j, cost);
      offer(j, i, cost);
    }
  };

  // Returns how many merged.
  auto merge_partners = [&] {
    renumbered.assign(count, 0);
    i32 kept = 0, merged = 0;
    for (i32 i = 0; i < count; i++) {
      i32 other = partner[i];
      if (other >= 0 && other < i && partner[other] == i) {
        i32 into = renumbered[i] = renumbered[other];
        f32 a = voices.say[into], b = voices.say[i], part = b / (a + b);
        voices.say[into] = a + b;
        voices.loudness[into] = (voices.loudness[into] * area[into] + voices.loudness[i] * area[i]) /
                                (area[into] + area[i]);
        if (evidence.grain) {
          f32 share = area[i] / (area[into] + area[i]);
          for (int c = 0; c < CHANNELS; c++) {
            grained[into][c] += share * (grained[i][c] - grained[into][c]);
          }
        }
        area[into] += area[i];
        for (int c = 0; c < CHANNELS; c++) color[into][c] += part * (color[i][c] - color[into][c]);
        merged++;
      } else {
        i32 to = renumbered[i] = kept++;
        area[to] = area[i];
        voices.say[to] = voices.say[i];
        voices.loudness[to] = voices.loudness[i];
        color[to] = color[i];
        if (evidence.grain) grained[to] = grained[i];
      }
    }
    count = kept;
    return merged;
  };

  auto renumber_borders = [&] {
    std::size_t kept = 0;
    for (std::size_t q = 0; q < borders.first.size(); q++) {
      i32 i = renumbered[borders.first[q]], j = renumbered[borders.second[q]];
      if (i == j) continue;
      borders.first[kept] = i;
      borders.second[kept] = j;
      borders.length[kept++] = borders.length[q];
    }
    borders.first.resize(kept);
    borders.second.resize(kept);
    borders.length.resize(kept);
    combine_duplicates(borders, count);
  };

  for (std::size_t step = 0; step < plan.prices.size(); step++) {
    report(Stage::FindingShapes, plan.progress_from + (plan.progress_to - plan.progress_from) *
                                                          step / plan.prices.size());
    for (int pass = 0; plan.patience == Patience::UntilDone || pass < MOST_PASSES; pass++) {
      find_partners(plan.prices[step]);
      i32 merged = merge_partners();
      if (!merged) break;
      renumber_borders();
      for (i32 &region : merged_into) region = renumbered[region];
      if (plan.patience == Patience::UntilSlow && merged < SLOW_PART * count) break;
    }
  }

  for (i32 &label : regions.label) label = merged_into[label];
  regions.count = count;
}

// Prices from one to the other, each the same number of times the one before.
std::vector<f64> rising_prices(f64 from, f64 to, int count) {
  std::vector<f64> prices(count);
  for (int i = 0; i < count; i++) {
    prices[i] = from * std::pow(to / from, static_cast<f64>(i) / (count - 1));
  }
  return prices;
}

// ----------------------------------------------------------------------- blended edges

// Pixels without a label join the neighbor with the closest color.
void fill_unlabeled(const Evidence &evidence, Regions &regions, const std::vector<Lab> &color) {
  std::vector<i32> open;
  for (std::size_t p = 0; p < regions.label.size(); p++) {
    if (regions.label[p] == UNLABELED) open.push_back(static_cast<i32>(p));
  }
  std::vector<std::pair<i32, i32>> found;  // pixel, label
  while (!open.empty()) {
    found.clear();
    std::size_t left = 0;
    for (i32 p : open) {
      f32 least = 1e30f;
      i32 closest = UNLABELED;
      each_neighbor(evidence.size, p % evidence.size.width, p / evidence.size.width,
                    [&](std::size_t neighbor) {
                      i32 label = regions.label[neighbor];
                      if (label == UNLABELED) return;
                      f32 difference = squared_distance(evidence.lab[p], color[label]);
                      if (difference < least) {
                        least = difference;
                        closest = label;
                      }
                    });
      if (closest == UNLABELED) {
        open[left++] = p;
      } else {
        found.push_back({p, closest});
      }
    }
    if (found.empty()) return;
    open.resize(left);
    for (auto [p, label] : found) regions.label[p] = label;
  }
}

struct BlendError {
  f32 seen, grained;  // in CIELAB, and in units of grain
};

// The least error a pixel would have if it were only a blend of two larger regions nearby.
BlendError error_as_blend(const Evidence &evidence, const Regions &regions, int x, int y,
                   const RegionMeans<Srgb> &means) {
  constexpr int MOST_NEARBY = 21;  // more than the pixels in a disc of the widest reach
  const std::size_t p = evidence.size.at(x, y);
  const i32 own = regions.label[p];
  const int reach = evidence.lookout.blend;

  i32 nearby[MOST_NEARBY];
  int count = 0;
  for (int dy = -reach; dy <= reach; dy++) {
    for (int dx = -reach; dx <= reach; dx++) {
      if (dy * dy + dx * dx > reach * reach || !evidence.size.contains(x + dx, y + dy)) continue;
      i32 label = regions.label[evidence.size.at(x + dx, y + dy)];
      if (label == own || means.area[label] <= means.area[own]) continue;
      if (std::find(nearby, nearby + count, label) == nearby + count) nearby[count++] = label;
    }
  }

  BlendError least = {1e6f, 1e6f};
  for (int i = 0; i < count; i++) {
    for (int j = i; j < count; j++) {
      if (j == i && count > 1) continue;  // a pair already includes either color on its own
      const Rgb &a = means.color[nearby[i]], &b = means.color[nearby[j]];
      f32 along = 0, whole = 0;
      for (int c = 0; c < CHANNELS; c++) {
        f32 step = b[c] - a[c];
        along += (evidence.rgb[p][c] - a[c]) * step;
        whole += step * step;
      }
      f32 part = whole > 0 ? clamp(along / whole, 0.f, 1.f) : 0;
      Rgb blend;
      for (int c = 0; c < CHANNELS; c++) blend[c] = a[c] + part * (b[c] - a[c]);
      least.seen = std::min(least.seen, squared_distance(evidence.lab[p], to_lab(blend)));
      if (evidence.grain) {
        least.grained = std::min(
            least.grained, squared_distance(evidence.grained[p], evidence.grain.measure(blend)));
      }
    }
  }
  return least;
}

// Dissolving a region can make its neighbor thin in turn. That settles in a few rounds.
constexpr int DISSOLVE_ROUNDS = 4;

// A thin region survives only if "it is just a blended edge" costs more than the shape does.
void dissolve_blends(const Evidence &evidence, Regions &regions, f64 price) {
  const Size size = evidence.size;
  for (int round = 0; round < DISSOLVE_ROUNDS; round++) {
    RegionMeans<Cielab> means = region_means(regions, evidence.lab);
    RegionMeans<Srgb> rgb_means = region_means(regions, evidence.rgb);
    const std::vector<f32> &area = means.area;

    std::vector<f32> perimeter(regions.count);
    {
      Borders borders = find_borders(size, regions);
      for (std::size_t q = 0; q < borders.first.size(); q++) {
        perimeter[borders.first[q]] += borders.length[q];
        perimeter[borders.second[q]] += borders.length[q];
      }
    }

    Mask thin(regions.count);
    bool any = false;
    for (i32 i = 0; i < regions.count; i++) {
      f32 width = 2 * area[i] / std::max(perimeter[i], 1.f);
      thin[i] = width < 2 * evidence.lookout.blend;
      any |= thin[i];
    }
    if (!any) return;

    // How much better the shape explains its pixels, to the eye and in units of grain.
    std::vector<f64> gain(regions.count), grain_gain(regions.count);
    for (int y = 0; y < size.height; y++) {
      for (int x = 0; x < size.width; x++) {
        std::size_t p = size.at(x, y);
        i32 region = regions.label[p];
        if (!thin[region]) continue;
        f32 as_shape = squared_distance(evidence.lab[p], means.color[region]);
        BlendError as_blend = error_as_blend(evidence, regions, x, y, rgb_means);
        gain[region] +=
            proof(as_blend.seen, evidence.loudness[p]) - proof(as_shape, evidence.loudness[p]);
        if (evidence.grain) {
          grain_gain[region] +=
              as_blend.grained - squared_distance(evidence.grained[p],
                                                  evidence.grain.measure(rgb_means.color[region]));
        }
      }
    }

    // The largest region always stays, so that there is something to join.
    i32 largest = static_cast<i32>(std::max_element(area.begin(), area.end()) - area.begin());
    Mask dissolved(regions.count);
    any = false;
    for (i32 i = 0; i < regions.count; i++) {
      const f64 border = perimeter[i] / 2 + REGION_PRICE;
      const bool earned = gain[i] > price * border &&
                          (!evidence.grain || grain_gain[i] > evidence.grain.price * border);
      if (i == largest || !thin[i] || earned) continue;
      dissolved[i] = 1;
      any = true;
    }
    if (!any) return;

    for (i32 &label : regions.label) {
      if (dissolved[label]) label = UNLABELED;
    }
    fill_unlabeled(evidence, regions, means.color);
    separate_shapes(size, regions);
  }
}

// ----------------------------------------------------------------------------- borders

// The price of a border around one pixel, in squared color difference, if none of the pixels
// around it belonged to its region.
constexpr f32 PIXEL_BORDER_PRICE = 90;
// The same for grain, compared to its own price.
constexpr f32 PIXEL_BORDER_PART = 90 / 37.f;
constexpr f32 CONTRAST_PRICE = 0.2f;  // with fixed colors: per squared difference between them
constexpr int IMPROVE_PASSES = 25, MEASURE_EVERY = 5;
constexpr std::size_t FEW_MOVES = 50;  // when only this many pixels still move, nobody sees it

}  // namespace

Lookout lookout(bool enlarged) {
  return enlarged ? Lookout{2, WIDE_DISC, 0} : Lookout{1, SMALL_DISC, SPECK_PRICE};
}

Borders find_borders(Size size, const Regions &regions) {
  const std::vector<i32> &label = regions.label;
  // Calls visit(label, label) for every two neighboring pixels that differ.
  auto each_step = [&](auto visit) {
    for (int y = 0; y < size.height; y++) {
      for (int x = 0; x < size.width; x++) {
        std::size_t p = size.at(x, y);
        if (x + 1 < size.width && label[p] != label[p + 1]) visit(label[p], label[p + 1]);
        if (y + 1 < size.height && label[p] != label[p + size.width]) {
          visit(label[p], label[p + size.width]);
        }
      }
    }
  };

  // Counted first: at the start there are two for every pixel, and growing would copy them all.
  std::size_t count = 0;
  each_step([&](i32, i32) { count++; });
  Borders borders;
  borders.first.reserve(count);
  borders.second.reserve(count);
  borders.length.assign(count, 1);
  each_step([&](i32 a, i32 b) {
    borders.first.push_back(std::min(a, b));
    borders.second.push_back(std::max(a, b));
  });
  if (!one_per_pixel(regions)) combine_duplicates(borders, regions.count);
  return borders;
}

void separate_shapes(Size size, Regions &regions) {
  std::vector<i32> &label = regions.label;
  std::vector<i32> parent(label.size());
  auto find = [&](i32 a) {
    while (parent[a] != a) a = parent[a] = parent[parent[a]];
    return a;
  };
  for (int y = 0; y < size.height; y++) {
    for (int x = 0; x < size.width; x++) {
      i32 p = static_cast<i32>(size.at(x, y));
      parent[p] = p;
      if (x && label[p - 1] == label[p]) parent[p] = find(p - 1);
      if (y && label[p - size.width] == label[p]) {
        i32 a = find(p), b = find(p - size.width);
        parent[std::max(a, b)] = std::min(a, b);
      }
    }
  }
  // The first pixel of a shape is its root, so its new label is known before the others need it.
  regions.count = 0;
  for (std::size_t p = 0; p < label.size(); p++) {
    i32 root = find(static_cast<i32>(p));
    label[p] = root == static_cast<i32>(p) ? regions.count++ : label[root];
  }
}

std::vector<Lab> quiet_colors(const Evidence &evidence, const Regions &regions) {
  if (one_per_pixel(regions)) return evidence.lab;
  std::vector<Color<Cielab, f64>> sum(regions.count);
  std::vector<f64> weight(regions.count);
  for (std::size_t p = 0; p < regions.label.size(); p++) {
    i32 region = regions.label[p];
    f64 own = say(evidence.loudness[p]);
    weight[region] += own;
    for (int c = 0; c < CHANNELS; c++) sum[region][c] += own * evidence.lab[p][c];
  }
  std::vector<Lab> color(regions.count);
  for (i32 i = 0; i < regions.count; i++) {
    for (int c = 0; c < CHANNELS; c++) color[i][c] = sum[i][c] / std::max(weight[i], 1e-9);
  }
  return color;
}

void improve_borders(const Evidence &evidence, Regions &regions, const std::vector<Lab> *fixed) {
  constexpr int MOST_CHOICES = 5;  // its own region, and four neighbors
  const Size size = evidence.size;
  const std::span<const int> disc = evidence.lookout.disc;
  const int radius = evidence.lookout.disc_radius();
  std::vector<i32> &label = regions.label;
  std::vector<Lab> measured;
  // With fixed colors there is nothing to invent.
  const bool grain = evidence.grain && !fixed;
  std::vector<Rgb> grained;
  const f32 per_grain_price =
      grain ? PIXEL_BORDER_PRICE / (PIXEL_BORDER_PART * evidence.grain.price) : 0;
  const std::vector<Lab> &color = fixed ? *fixed : measured;
  Mask changed_nearby(label.size(), 1);

  // The region that pixel (x, y) fits best.
  auto best_region = [&](int x, int y) {
    const std::size_t p = size.at(x, y);
    const i32 own = label[p];
    i32 choices[MOST_CHOICES] = {own};
    int count = 1;
    each_neighbor(size, x, y, [&](std::size_t neighbor) {
      i32 other = label[neighbor];
      if (std::find(choices, choices + count, other) == choices + count) choices[count++] = other;
    });
    if (count == 1) return own;

    int same[MOST_CHOICES] = {}, total = 0;
    for (int v = std::max(0, y - radius); v <= std::min(size.height - 1, y + radius); v++) {
      int half = disc[v - y + radius];
      int from = std::max(0, x - half), to = std::min(size.width - 1, x + half);
      const i32 *row = &label[size.at(0, v)];
      total += to - from + 1;
      for (int i = 0; i < count; i++) {
        int found = 0;
        for (int u = from; u <= to; u++) found += row[u] == choices[i];
        same[i] += found;
      }
    }

    f32 border_price = PIXEL_BORDER_PRICE;
    if (fixed) {
      for (int i = 1; i < count; i++) {
        border_price = std::max(
            border_price, CONTRAST_PRICE * squared_distance(color[choices[i]], color[own]));
      }
    }

    f32 least = 1e30f;
    i32 best = own;
    for (int i = 0; i < count; i++) {
      f32 error = proof(squared_distance(evidence.lab[p], color[choices[i]]), evidence.loudness[p]);
      if (grain) {
        error = std::min(error, per_grain_price * squared_distance(evidence.grained[p],
                                                                   grained[choices[i]]));
      }
      f32 cost = error + border_price * (1.f - static_cast<f32>(same[i]) / total);
      if (cost < least) {
        least = cost;
        best = choices[i];
      }
    }
    return best;
  };

  std::vector<std::pair<i32, i32>> moves;  // pixel, label
  for (int pass = 0; pass < IMPROVE_PASSES; pass++) {
    report(Stage::FindingShapes, 0.8 + 0.1 * pass / IMPROVE_PASSES);
    if (!fixed && pass % MEASURE_EVERY == 0) {
      measured = quiet_colors(evidence, regions);
      if (grain) grained = region_means(regions, evidence.grained).color;
      std::fill(changed_nearby.begin(), changed_nearby.end(), 1);
    }

    // All pixels choose before any of them moves, so the order does not matter.
    moves.clear();
    for (int y = 0; y < size.height; y++) {
      for (int x = 0; x < size.width; x++) {
        std::size_t p = size.at(x, y);
        if (!changed_nearby[p]) continue;
        changed_nearby[p] = 0;
        i32 best = best_region(x, y);
        if (best != label[p]) moves.push_back({static_cast<i32>(p), best});
      }
    }
    for (auto [p, best] : moves) {
      label[p] = best;
      int x = p % size.width, y = p / size.width;
      int from = std::max(0, x - radius), to = std::min(size.width - 1, x + radius);
      for (int v = std::max(0, y - radius); v <= std::min(size.height - 1, y + radius); v++) {
        std::memset(&changed_nearby[size.at(from, v)], 1, to - from + 1);
      }
    }
    if (moves.size() < FEW_MOVES) break;
  }
}

// Merging starts far below the real price and rises to it, so that what belongs together most
// merges first. Blended edges are taken out on the way, before they grow into shapes.
Regions find_regions(const Evidence &evidence, f64 price, f64 unseen) {
  Regions regions{std::vector<i32>(evidence.size.pixels()),
                  static_cast<i32>(evidence.size.pixels())};
  std::iota(regions.label.begin(), regions.label.end(), 0);

  merge_regions(evidence, regions, {rising_prices(price / 4096, price / 8, 10), price, 0, 0.55});
  dissolve_blends(evidence, regions, price);
  merge_regions(evidence, regions, {rising_prices(price / 6, price, 6), price, 0.65, 0.7});
  dissolve_blends(evidence, regions, price);
  improve_borders(evidence, regions);
  separate_shapes(evidence.size, regions);
  dissolve_blends(evidence, regions, price);
  merge_regions(evidence, regions, {{price}, price, 0.95, 1, Patience::UntilDone,
                                    evidence.lookout.speck_price, unseen});
  separate_shapes(evidence.size, regions);
  return regions;
}
