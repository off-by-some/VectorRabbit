#include "rendering.hpp"

#include <cstring>
#include <utility>

namespace {

constexpr f64 BLUR_STEP = 0.2, INVISIBLE_BLUR = 0.2;
constexpr int MOST_BLUR_STEPS = 8;

// A region's expected color counts as much as this many pixels. It matters to regions so small
// that no pixel shows their color alone.
constexpr f64 EXPECTED_WEIGHT = .25;

// Half of a symmetric Gaussian, from the middle out, without the part that hardly counts.
std::vector<f32> gaussian(f64 spread) {
  int reach = (static_cast<int>(std::lround(spread * 8 + 1)) | 1) / 2;
  std::vector<f32> kernel(reach + 1);
  for (int i = 0; i <= reach; i++) kernel[i] = std::exp(-0.5 * i * i / (spread * spread));
  while (reach > 1 && kernel[reach] < 1e-3f) reach--;
  f64 sum = 0;
  for (int i = 0; i <= reach; i++) sum += i ? 2 * kernel[i] : kernel[i];
  kernel.resize(reach + 1);
  for (f32 &v : kernel) v /= sum;
  return kernel;
}

// Beyond its edge the picture is mirrored.
int mirrored(int i, int count) {
  while (i < 0 || i >= count) i = i < 0 ? -1 - i : 2 * count - 1 - i;
  return i;
}

// out = the middle row, and pairs of rows at the same distance from it, weighted by the kernel.
template <class RowBefore, class RowAfter>
void weigh_rows(const std::vector<f32> &kernel, f32 *__restrict out, std::size_t count,
                const f32 *middle, RowBefore before, RowAfter after) {
  const f32 middle_weight = kernel[0];
  for (std::size_t i = 0; i < count; i++) out[i] = middle_weight * middle[i];
  for (std::size_t j = 1; j < kernel.size(); j++) {
    const f32 *a = before(static_cast<int>(j)), *b = after(static_cast<int>(j)), weight = kernel[j];
    for (std::size_t i = 0; i < count; i++) out[i] += weight * (a[i] + b[i]);
  }
}

// Symmetric, so blurring an error also traces it back to the drawing before the blur. `in` and
// `out` may be the same: rows wait in a small ring until no other row needs them, which also keeps
// them in the processor's cache.
void blur_image(Size size, f64 spread, const std::vector<Rgb> &in, std::vector<Rgb> &out) {
  if (spread < INVISIBLE_BLUR) {
    if (&in != &out) out = in;
    return;
  }
  const std::vector<f32> kernel = gaussian(spread);
  const int reach = static_cast<int>(kernel.size()) - 1, rows = 2 * reach + 1;
  const std::size_t row = static_cast<std::size_t>(size.width) * CHANNELS;
  const std::size_t margin = static_cast<std::size_t>(reach) * CHANNELS;
  std::vector<f32> padded(row + 2 * margin), ring(row * rows);
  f32 *const middle = &padded[margin];

  auto blur_sideways = [&](int y) {
    const f32 *source = flat(in) + y * row;
    std::memcpy(middle, source, row * sizeof(f32));
    for (int i = 0; i < reach; i++) {
      for (int c = 0; c < CHANNELS; c++) {
        padded[(reach - 1 - i) * CHANNELS + c] =
            source[mirrored(-1 - i, size.width) * CHANNELS + c];
        padded[(reach + size.width + i) * CHANNELS + c] =
            source[mirrored(size.width + i, size.width) * CHANNELS + c];
      }
    }
    weigh_rows(
        kernel, &ring[(y % rows) * row], row, middle,
        [&](int j) { return middle - CHANNELS * j; }, [&](int j) { return middle + CHANNELS * j; });
  };

  int ready = 0;
  for (int y = 0; y < size.height; y++) {
    for (; ready < size.height && ready <= y + reach; ready++) blur_sideways(ready);
    auto waiting = [&](int i) { return &ring[(mirrored(i, size.height) % rows) * row]; };
    weigh_rows(
        kernel, flat(out) + y * row, row, waiting(y), [&](int j) { return waiting(y - j); },
        [&](int j) { return waiting(y + j); });
  }
}

}  // namespace

Rendering::Rendering(Size size, std::vector<Paint> own_colors, std::vector<Rgb> picture, f64 blur)
    : colors(std::move(own_colors)),
      wanted(std::move(picture)),
      size_(size),
      blur_(blur),
      drawn_(size.pixels()),
      error_(size.pixels()) {}

// Exact coverage: each edge leaves its step in color where it crosses a row, and a running sum
// along the row fills everything to the right of it.
void Rendering::paint(const std::vector<Point> &points, const std::vector<Edge> &edges,
                      const std::vector<Paint> &with) {
  std::fill(drawn_.begin(), drawn_.end(), Rgb{});
  for (const Edge &edge : edges) {
    Point a = points[edge.from], b = points[edge.to];
    if (a.y == b.y) continue;
    const f64 height = b.y - a.y;
    const auto [left, right] = edge.sides;
    Paint step;
    for (int c = 0; c < CHANNELS; c++) {
      step[c] = (left != OUTSIDE ? with[left][c] : 0) - (right != OUTSIDE ? with[right][c] : 0);
    }
    each_crossing(a, b, [&](Crossing at) {
      if (at.row < 0 || at.row >= size_.height || at.column >= size_.width) return;
      f64 covered = at.part() * height;
      f64 here = at.column < 0 ? 1 : 1 - (at.x - at.column);  // the rest is for the next pixel
      int column = std::max(at.column, 0);
      Rgb *pixel = &drawn_[size_.at(column, at.row)];
      for (int c = 0; c < CHANNELS; c++) {
        pixel[0][c] += step[c] * covered * here;
        if (column + 1 < size_.width) pixel[1][c] += step[c] * covered * (1 - here);
      }
    });
  }
  for (int y = 0; y < size_.height; y++) {
    Paint sum = {};
    Rgb *row = &drawn_[size_.at(0, y)];
    for (int x = 0; x < size_.width; x++) {
      for (int c = 0; c < CHANNELS; c++) row[x][c] = sum[c] += row[x][c];
    }
  }
}

f64 Rendering::compare(const std::vector<Point> &points, const std::vector<Edge> &edges) {
  paint(points, edges, colors);
  return compare_drawn();
}

f64 Rendering::compare_drawn() {
  traced_back_ = false;
  blur_image(size_, blur_, drawn_, error_);
  // This runs for every step of every search. Over flat rows it handles four numbers at a time.
  const std::size_t row = static_cast<std::size_t>(size_.width) * CHANNELS;
  f32 *__restrict error = flat(error_);
  const f32 *picture = flat(wanted);
  f64 total = 0;
  for (int y = 0; y < size_.height; y++, error += row, picture += row) {
    f32 in_row = 0;  // fast, and a row is short enough to stay precise
    for (std::size_t i = 0; i < row; i++) {
      error[i] -= picture[i];
      in_row += error[i] * error[i];
    }
    total += in_row;
  }
  return total;
}

void Rendering::trace_error_back() {
  if (!traced_back_) blur_image(size_, blur_, error_, error_);
  traced_back_ = true;
}

// The error is summed exactly over every region: along its borders, from running sums of the rows.
void Rendering::improve_colors(const Mesh &mesh) {
  trace_error_back();
  std::vector<Rgb> &before = drawn_;  // per pixel: the sum of the error to its left
  for (int y = 0; y < size_.height; y++) {
    Paint sum = {};
    for (std::size_t p = size_.at(0, y); p < size_.at(0, y + 1); p++) {
      for (int c = 0; c < CHANNELS; c++) {
        before[p][c] = sum[c];
        sum[c] += error_[p][c];
      }
    }
  }

  std::vector<Paint> error_sum(colors.size());
  areas.assign(colors.size(), 0);
  for (const Edge &edge : mesh.edges) {
    Point a = mesh.points[edge.from], b = mesh.points[edge.to];
    if (a.y == b.y) continue;
    const f64 height = b.y - a.y;
    f64 area = 0;
    Paint sum = {};
    each_crossing(a, b, [&](Crossing at) {
      if (at.row < 0 || at.row >= size_.height) return;
      int column = clamp(at.column, 0, size_.width - 1);
      std::size_t p = size_.at(column, at.row);
      f64 covered = at.part() * height;
      area += at.x * covered;
      for (int c = 0; c < CHANNELS; c++) {
        sum[c] += (before[p][c] + (at.x - column) * error_[p][c]) * covered;
      }
    });
    if (const i32 left = edge.sides.left; left != OUTSIDE) {
      areas[left] -= area;
      for (int c = 0; c < CHANNELS; c++) error_sum[left][c] -= sum[c];
    }
    if (const i32 right = edge.sides.right; right != OUTSIDE) {
      areas[right] += area;
      for (int c = 0; c < CHANNELS; c++) error_sum[right][c] += sum[c];
    }
  }

  // Tiny areas would make huge steps, so an area counts as at least this much.
  const f64 least_area = expected.empty() ? 1. : .5;
  const f64 weight = expected.empty() ? 0 : EXPECTED_WEIGHT;
  for (std::size_t i = 0; i < colors.size(); i++) {
    for (int c = 0; c < CHANNELS; c++) {
      f64 &color = colors[i][c];
      f64 lean = expected.empty() ? 0 : weight * (color - expected[i][c]);
      f64 step = (error_sum[i][c] + lean) / (std::max(areas[i], least_area) + weight);
      color = clamp(color - step, 0., 255.);
    }
  }
}

void Rendering::estimate_blur(const Mesh &mesh, BlurSearch search) {
  paint(mesh.points, mesh.edges, colors);
  int first = 0, last = MOST_BLUR_STEPS;
  if (search == BlurSearch::Nearby) {
    int now = static_cast<int>(std::lround(blur_ / BLUR_STEP));
    first = std::max(0, now - 1);
    last = std::min(MOST_BLUR_STEPS, now + 1);
  }
  f64 least = 1e300;
  int best = first;
  for (int i = first; i <= last; i++) {
    blur_ = i * BLUR_STEP;
    f64 error = compare_drawn();
    if (error < least) {
      least = error;
      best = i;
    }
  }
  blur_ = best * BLUR_STEP;
}
