#include "fills.hpp"

namespace {

constexpr f64 FEWEST_PIXELS = 16;  // inside a region, to say anything about a gradient
constexpr f32 LOUD = 1;            // rings beside an edge are not a gradient
constexpr int LEAST_CHANGE = 3;    // of a channel, from end to end: less cannot be seen

// The best plane through the colors of a region that changes along one direction only.
struct Slope {
  f64 pixels = 0;
  Point center = {0, 0};
  Paint mean = {};
  // Sums over pixels: of their distance to the center, and of that times their color. Starting at
  // one pixel keeps very thin regions solvable.
  f64 xx = 1, xy = 0, yy = 1;
  Paint color_x = {}, color_y = {};

  bool worthwhile = false;
  Point along = {0, 0};  // place along the gradient = dot(pixel - center, along)
  Paint change = {};     // of the color, per unit of that place
  f64 low = 1e300, high = -1e300;
  f64 error = 0, flat_error = 0;  // as a gradient, and in one color

  f64 place(Point pixel) const { return dot(pixel - center, along); }
  void solve();
};

// Reduced-rank regression: with B the sums with the color, the strongest direction of
// M^(-1/2) B, where M is the matrix of xx, xy and yy.
void Slope::solve() {
  if (pixels < FEWEST_PIXELS) return;
  f64 root_det = std::sqrt(xx * yy - xy * xy), trace = std::sqrt(xx + yy + 2 * root_det);
  f64 p = (xx + root_det) / trace, q = xy / trace, s = (yy + root_det) / trace;  // M^(1/2)
  f64 inverse = 1 / (p * s - q * q);
  Paint x, y;
  f64 g11 = 0, g12 = 0, g22 = 0;
  for (int c = 0; c < CHANNELS; c++) {
    x[c] = (s * color_x[c] - q * color_y[c]) * inverse;
    y[c] = (p * color_y[c] - q * color_x[c]) * inverse;
    g11 += x[c] * x[c];
    g12 += x[c] * y[c];
    g22 += y[c] * y[c];
  }
  Point strongest = polar(0.5 * std::atan2(2 * g12, g11 - g22));
  f64 gain = 0;
  for (int c = 0; c < CHANNELS; c++) {
    change[c] = strongest.x * x[c] + strongest.y * y[c];
    gain += change[c] * change[c];
  }
  along = {(s * strongest.x - q * strongest.y) * inverse,
           (p * strongest.y - q * strongest.x) * inverse};
  worthwhile = gain > std::log(pixels) * COLOR_NOISE * COLOR_NOISE;
}

// Pixels with nothing but their own region around them, where no edge blends in.
Mask find_inside(Size size, const Regions &regions, const std::vector<f32> &loudness) {
  const std::vector<i32> &label = regions.label;
  Mask off_border(label.size(), 1), inside(label.size());
  for (int y = 0; y < size.height; y++) {
    for (int x = 0; x < size.width; x++) {
      std::size_t p = size.at(x, y), below = p + size.width;
      if (x + 1 < size.width && label[p] != label[p + 1]) off_border[p] = off_border[p + 1] = 0;
      if (y + 1 < size.height && label[p] != label[below]) off_border[p] = off_border[below] = 0;
    }
  }
  auto clear_around = [&](int x, int y) {
    for (int v = std::max(0, y - 1); v <= std::min(size.height - 1, y + 1); v++) {
      for (int u = std::max(0, x - 1); u <= std::min(size.width - 1, x + 1); u++) {
        if (!off_border[size.at(u, v)]) return false;
      }
    }
    return true;
  };
  for (int y = 0; y < size.height; y++) {
    for (int x = 0; x < size.width; x++) {
      std::size_t p = size.at(x, y);
      inside[p] = loudness[p] <= LOUD && clear_around(x, y);
    }
  }
  return inside;
}

std::optional<Gradient> make_gradient(const Slope &slope) {
  f64 squared = slope.along.x * slope.along.x + slope.along.y * slope.along.y;
  if (!slope.worthwhile || slope.error >= slope.flat_error || slope.high <= slope.low ||
      squared <= 0) {
    return {};
  }
  Gradient gradient;
  auto point_at = [&](f64 place) {
    return Point{slope.center.x + slope.along.x / squared * place,
                 slope.center.y + slope.along.y / squared * place};
  };
  gradient.from = point_at(slope.low);
  gradient.to = point_at(slope.high);
  int most_change = 0;
  for (int c = 0; c < CHANNELS; c++) {
    auto level_at = [&](f64 place) {
      return clamp(static_cast<int>(std::lround(slope.mean[c] + place * slope.change[c])), 0, 255);
    };
    int start = gradient.start.color[c] = level_at(slope.low);
    int end = gradient.end.color[c] = level_at(slope.high);
    most_change = std::max(most_change, std::abs(start - end));
  }
  if (most_change < LEAST_CHANGE) return {};
  return gradient;
}

}  // namespace

Shading fit_shading(Size size, const Regions &regions, const std::vector<Rgb> &image,
                    const std::vector<f32> &loudness, const std::vector<Paint> &colors) {
  const Mask inside = find_inside(size, regions, loudness);
  std::vector<Slope> slopes(regions.count);

  // Calls visit(slope of its region, pixel index, middle of the pixel) for every pixel.
  auto each_pixel = [&](auto visit) {
    for (int y = 0; y < size.height; y++) {
      for (int x = 0; x < size.width; x++) {
        std::size_t p = size.at(x, y);
        visit(slopes[regions.label[p]], p, Point{x + .5, y + .5});
      }
    }
  };

  each_pixel([&](Slope &slope, std::size_t p, Point pixel) {
    if (!inside[p]) return;
    slope.pixels++;
    slope.center = slope.center + pixel;
    for (int c = 0; c < CHANNELS; c++) slope.mean[c] += image[p][c];
  });
  for (Slope &slope : slopes) {
    f64 pixels = std::max(slope.pixels, 1.);
    slope.center = {slope.center.x / pixels, slope.center.y / pixels};
    for (f64 &v : slope.mean.channel) v /= pixels;
  }
  each_pixel([&](Slope &slope, std::size_t p, Point pixel) {
    if (!inside[p]) return;
    Point off = pixel - slope.center;
    slope.xx += off.x * off.x;
    slope.xy += off.x * off.y;
    slope.yy += off.y * off.y;
    for (int c = 0; c < CHANNELS; c++) {
      f64 difference = image[p][c] - slope.mean[c];
      slope.color_x[c] += off.x * difference;
      slope.color_y[c] += off.y * difference;
    }
  });
  for (Slope &slope : slopes) slope.solve();

  each_pixel([&](Slope &slope, std::size_t p, Point pixel) {
    if (!inside[p] || !slope.worthwhile) return;
    f64 place = slope.place(pixel);
    slope.low = std::min(slope.low, place);
    slope.high = std::max(slope.high, place);
  });
  each_pixel([&](Slope &slope, std::size_t p, Point pixel) {
    if (!slope.worthwhile) return;
    f64 place = clamp(slope.place(pixel), slope.low, slope.high);
    for (int c = 0; c < CHANNELS; c++) {
      f64 off = slope.mean[c] + place * slope.change[c] - image[p][c];
      f64 off_flat = colors[regions.label[p]][c] - image[p][c];
      slope.error += off * off;
      slope.flat_error += off_flat * off_flat;
    }
  });

  Shading shading;
  shading.reserve(regions.count);
  for (const Slope &slope : slopes) shading.push_back(make_gradient(slope));
  return shading;
}

void shift_gradients(Shading &shading, const std::vector<Paint> &before,
                     const std::vector<Paint> &after) {
  for (std::size_t i = 0; i < shading.size(); i++) {
    if (!shading[i]) continue;
    for (int c = 0; c < CHANNELS; c++) {
      f64 change = after[i][c] - before[i][c];
      for (GradientStop *stop : {&shading[i]->start, &shading[i]->end}) {
        stop->color[c] = clamp(static_cast<int>(std::lround(stop->color[c] + change)), 0, 255);
      }
    }
  }
}

Slants to_slants(const Shading &shading, const std::vector<Paint> &colors) {
  auto has_gradient = [](const std::optional<Gradient> &gradient) { return gradient.has_value(); };
  if (std::none_of(shading.begin(), shading.end(), has_gradient)) return {};
  Slants slants(shading.size());
  for (std::size_t i = 0; i < shading.size(); i++) {
    if (!shading[i]) continue;
    const auto &[from, to, start, end] = *shading[i];
    f64 dx = to.x - from.x, dy = to.y - from.y, squared_length = dx * dx + dy * dy;
    for (int c = 0; c < CHANNELS; c++) {
      f64 steepness = (end.color[c] - start.color[c]) / squared_length;
      slants[i].per_x[c] = steepness * dx;
      slants[i].per_y[c] = steepness * dy;
      slants[i].offset[c] =
          start.color[c] - colors[i][c] - steepness * (from.x * dx + from.y * dy);
    }
  }
  return slants;
}
