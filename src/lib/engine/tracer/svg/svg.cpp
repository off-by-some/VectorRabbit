#include "svg.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <unordered_map>

namespace {

constexpr int PER_PIXEL = 100;       // coordinates are written in hundredths of a pixel
constexpr f64 STRAIGHT = 2;          // hundredths: a curve that bends less is written as a line
constexpr const char *SEAM = "1.5";  // pixels: how wide the seams between shapes are painted over

struct GridPoint {
  i32 x, y;
  bool operator==(const GridPoint &) const = default;
};
GridPoint to_grid(Point p) {
  return {static_cast<i32>(std::lround(p.x * PER_PIXEL)),
          static_cast<i32>(std::lround(p.y * PER_PIXEL))};
}

struct GridCurve {
  GridPoint start, start_handle, end_handle, end;
  GridCurve reversed() const { return {end, end_handle, start_handle, start}; }
};

template <class... Values>
std::string format(const char *pattern, Values... values) {
  char text[400];
  std::snprintf(text, sizeof text, pattern, values...);
  return text;
}

// Numbers without zeros that say nothing. A minus sign separates as well as a space does.
void write_number(std::string &out, i32 hundredths) {
  if (hundredths < 0) {
    out += '-';
    hundredths = -hundredths;
  }
  const i32 whole = hundredths / PER_PIXEL, rest = hundredths % PER_PIXEL;
  if (whole || !rest) out += std::to_string(whole);
  if (!rest) return;
  out += '.';
  out += static_cast<char>('0' + rest / 10);
  if (rest % 10) out += static_cast<char>('0' + rest % 10);
}
void write_next_number(std::string &out, i32 hundredths) {
  if (hundredths >= 0) out += ' ';
  write_number(out, hundredths);
}

void write_move(std::string &out, GridPoint to) {
  out += 'M';
  write_number(out, to.x);
  write_next_number(out, to.y);
}

void write_curve(std::string &out, const GridCurve &curve) {
  const auto [a, b, c, e] = curve;
  f64 dx = e.x - a.x, dy = e.y - a.y, length = std::hypot(dx, dy);
  if (length > 0) {
    f64 bend = std::max(std::fabs(dx * (b.y - a.y) - dy * (b.x - a.x)),
                        std::fabs(dx * (c.y - a.y) - dy * (c.x - a.x))) /
               length;
    if (bend < STRAIGHT) {
      out += 'l';
      write_number(out, e.x - a.x);
      write_next_number(out, e.y - a.y);
      return;
    }
  } else if (b == a) {
    return;
  }
  out += 'c';
  write_number(out, b.x - a.x);
  write_next_number(out, b.y - a.y);
  for (GridPoint p : {c, e}) {
    write_next_number(out, p.x - a.x);
    write_next_number(out, p.y - a.y);
  }
}

template <class T>
std::string to_hex(const Color<Srgb, T> &color) {
  int level[CHANNELS];
  for (int c = 0; c < CHANNELS; c++) level[c] = static_cast<int>(std::lround(color[c]));
  std::string hex = format("#%02x%02x%02x", level[0], level[1], level[2]);
  bool doubled = hex[1] == hex[2] && hex[3] == hex[4] && hex[5] == hex[6];
  return doubled ? std::string{'#', hex[1], hex[3], hex[5]} : hex;
}

std::string write_gradient(std::size_t id, const Gradient &gradient) {
  const auto [x1, y1] = gradient.from;
  const auto [x2, y2] = gradient.to;
  const bool is_line = gradient.kind == Gradient::Kind::Line;
  const char *element = is_line ? "linearGradient" : "radialGradient";
  std::string where;
  if (is_line) {
    where = format("x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\"", x1, y1, x2, y2);
  } else if (const f64 radius = length(gradient.to - gradient.from);
             std::fabs(radius - gradient.width) < .01) {
    where = format("cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\"", x1, y1, radius);
  } else {  // a circle of one pixel, stretched
    const Point rim = gradient.to - gradient.from, side = across(unit(rim)) * gradient.width;
    where = format("cx=\"0\" cy=\"0\" r=\"1\" "
                   "gradientTransform=\"matrix(%.2f %.2f %.2f %.2f %.2f %.2f)\"",
                   rim.x, rim.y, side.x, side.y, x1, y1);
  }
  std::string stops;
  for (const GradientStop &stop : gradient.stops) {
    stops += "<stop";
    if (stop.at > 0) stops += format(" offset=\"%.4g\"", stop.at);
    stops += " stop-color=\"" + to_hex(stop.color) + "\"";
    if (stop.opacity < 1) stops += format(" stop-opacity=\"%.3g\"", stop.opacity);
    stops += "/>";
  }
  return format("<%s id=\"g%zu\" ", element, id) + where + " gradientUnits=\"userSpaceOnUse\">" +
         stops + "</" + element + ">\n";
}

bool is_solid(const Shape &shape) {
  if (shape.hidden || shape.opacity != 1) return false;
  if (!shape.gradient) return true;
  const std::vector<GradientStop> &stops = shape.gradient->stops;
  return std::all_of(stops.begin(), stops.end(), [](auto &stop) { return stop.opacity == 1; });
}

// The shapes that show, in the order they are written.
std::vector<i32> writing_order(const std::vector<Shape> &shapes) {
  std::vector<i32> order;
  std::unordered_map<int, f64> group_area;
  for (std::size_t i = 0; i < shapes.size(); i++) {
    if (shapes[i].hidden) continue;
    order.push_back(static_cast<i32>(i));
    if (shapes[i].group) group_area[*shapes[i].group] += shapes[i].area;
  }
  std::stable_sort(order.begin(), order.end(), [&](i32 a, i32 b) {
    const Shape &one = shapes[a], &other = shapes[b];
    if (one.group != other.group) {
      f64 area = group_area[*one.group], other_area = group_area[*other.group];
      return area != other_area ? area > other_area : *one.group < *other.group;
    }
    return one.area > other.area;
  });
  return order;
}

// Borders once more, in the form they are written.
class Paths {
 public:
  Paths(const std::vector<Border> &borders, std::size_t shapes)
      : curves_(borders.size()), forward_(borders.size()), around_(shapes) {
    for (std::size_t i = 0; i < borders.size(); i++) {
      for (const Bezier &b : borders[i].curves) {
        curves_[i].push_back(
            {to_grid(b.start), to_grid(b.start_handle), to_grid(b.end_handle), to_grid(b.end)});
        write_curve(forward_[i], curves_[i].back());
      }
      const auto [left, right] = borders[i].sides;
      if (right != OUTSIDE) around_[right].push_back({i, Direction::Forward});
      if (left != OUTSIDE) around_[left].push_back({i, Direction::Backward});
    }
  }

  enum class Direction { Forward, Backward };
  struct Part {  // of the outline of a shape
    std::size_t border;
    Direction direction;
  };
  const std::vector<Part> &around(std::size_t shape) const { return around_[shape]; }

  // Everything around a shape, joined into closed loops.
  std::string write_loops(std::size_t shape) const {
    const std::vector<Part> &parts = around_[shape];
    std::unordered_map<std::int64_t, std::vector<std::size_t>> starting_at;
    for (std::size_t i = 0; i < parts.size(); i++) {
      starting_at[key(start(parts[i]))].push_back(i);
    }
    Mask used(parts.size());
    // The last part that starts here and is not used yet.
    auto next_from = [&](GridPoint point) -> std::optional<std::size_t> {
      auto found = starting_at.find(key(point));
      if (found == starting_at.end()) return {};
      std::vector<std::size_t> &candidates = found->second;
      while (!candidates.empty() && used[candidates.back()]) candidates.pop_back();
      if (candidates.empty()) return {};
      return candidates.back();
    };

    std::string path;
    for (std::size_t i = 0; i < parts.size(); i++) {
      if (used[i]) continue;
      const GridPoint first = start(parts[i]);
      write_move(path, first);
      for (std::optional<std::size_t> part = i; part;) {
        used[*part] = 1;
        write_part(path, parts[*part]);
        GridPoint reached = end(parts[*part]);
        part = reached == first ? std::nullopt : next_from(reached);
      }
      path += 'z';
    }
    return path;
  }

  void write_line(std::string &out, std::size_t border) const {
    write_move(out, curves_[border].front().start);
    out += forward_[border];
  }

 private:
  static std::int64_t key(GridPoint p) {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(static_cast<std::uint32_t>(p.x))
                                         << 32 |
                                     static_cast<std::uint32_t>(p.y));
  }
  GridPoint start(Part part) const {
    const auto &curves = curves_[part.border];
    return part.direction == Direction::Forward ? curves.front().start : curves.back().end;
  }
  GridPoint end(Part part) const {
    const auto &curves = curves_[part.border];
    return part.direction == Direction::Forward ? curves.back().end : curves.front().start;
  }
  void write_part(std::string &out, Part part) const {
    if (part.direction == Direction::Forward) {
      out += forward_[part.border];
      return;
    }
    const auto &curves = curves_[part.border];
    for (auto curve = curves.rbegin(); curve != curves.rend(); ++curve) {
      write_curve(out, curve->reversed());
    }
  }

  std::vector<std::vector<GridCurve>> curves_;  // per border
  std::vector<std::string> forward_;            // per border, written in its own direction
  std::vector<std::vector<Part>> around_;       // per shape
};

}  // namespace

std::string write_svg(Size drawn_size, Size shown_size, const std::vector<Shape> &shapes,
                      const std::vector<Border> &borders) {
  const Paths paths(borders, shapes.size());
  const std::vector<i32> order = writing_order(shapes);
  std::vector<std::size_t> rank(shapes.size());
  for (std::size_t i = 0; i < order.size(); i++) rank[order[i]] = i;

  // Between two shapes that only touch, whatever is behind the picture would shine through. So
  // under all shapes goes a line along each border, in the color of the shape written first.
  std::string gradients, seams, fills;
  std::optional<int> group;
  for (i32 i : order) {
    const Shape &shape = shapes[i];
    if (shape.group != group) {
      fills += group ? "</g>\n<g>\n" : "<g>\n";
      group = shape.group;
    }
    std::string paint = to_hex(shape.color);
    if (shape.gradient) {
      gradients += write_gradient(i, *shape.gradient);
      paint = "url(#g" + std::to_string(i) + ")";
    }
    fills += "<path fill=\"" + paint + "\" d=\"" + paths.write_loops(i) + "\"";
    if (shape.opacity < 1) fills += format(" fill-opacity=\"%.3g\"", shape.opacity);
    fills += "/>\n";

    std::string seam;
    for (const Paths::Part &part : paths.around(i)) {
      const Sides &sides = borders[part.border].sides;
      if (sides.is_frame()) continue;
      i32 other = part.direction == Paths::Direction::Backward ? sides.right : sides.left;
      if (!is_solid(shape) || !is_solid(shapes[other]) || rank[other] <= rank[i]) continue;
      paths.write_line(seam, part.border);
    }
    if (!seam.empty()) seams += "<path stroke=\"" + paint + "\" d=\"" + seam + "\"/>\n";
  }
  if (group) fills += "</g>\n";

  return format("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" "
                "height=\"%d\" preserveAspectRatio=\"none\">\n<defs>\n",
                drawn_size.width, drawn_size.height, shown_size.width, shown_size.height) +
         gradients + "</defs>\n<g fill=\"none\" stroke-width=\"" + SEAM + "\">\n" + seams +
         "</g>\n" + fills + "</svg>\n";
}
