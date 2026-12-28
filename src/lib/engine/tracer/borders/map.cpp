#include "borders.hpp"

#include <unordered_map>
#include <utility>

namespace {

// Borders run between pixels, from grid point to grid point. Each grid point remembers which of
// the two steps that start there are still to be followed, and whether it is a node.
enum GridMark : std::uint8_t { STEP_RIGHT = 1, STEP_DOWN = 2, IS_NODE = 4 };

enum Direction { RIGHT, DOWN, LEFT, UP, DIRECTIONS };
constexpr int STEP_X[DIRECTIONS] = {1, 0, -1, 0};
constexpr int STEP_Y[DIRECTIONS] = {0, 1, 0, -1};

struct GridPoint {
  int x, y;
};

class Tracker {
 public:
  Tracker(Size size, const Regions &regions)
      : size_(size),
        regions_(regions),
        grid_{size.width + 1, size.height + 1},
        marks_(grid_.pixels()) {
    mark_steps();
    mark_nodes();
  }

  BorderMap track() && {
    follow_all(IS_NODE);
    // What is left has no node on it: closed borders.
    follow_all(STEP_RIGHT | STEP_DOWN);
    finish();
    return std::move(map_);
  }

 private:
  i32 region(int x, int y) const {
    return size_.contains(x, y) ? regions_.label[size_.at(x, y)] : OUTSIDE;
  }
  std::uint8_t &mark(int x, int y) { return marks_[grid_.at(x, y)]; }

  void mark_steps() {
    for (int y = 0; y < grid_.height; y++) {
      for (int x = 0; x < grid_.width; x++) {
        if (x < size_.width && region(x, y - 1) != region(x, y)) mark(x, y) |= STEP_RIGHT;
        if (y < size_.height && region(x - 1, y) != region(x, y)) mark(x, y) |= STEP_DOWN;
      }
    }
  }

  void mark_nodes() {
    for (int y = 0; y < grid_.height; y++) {
      for (int x = 0; x < grid_.width; x++) {
        int steps = !!(mark(x, y) & STEP_RIGHT) + !!(mark(x, y) & STEP_DOWN) +
                    (x && mark(x - 1, y) & STEP_RIGHT) + (y && mark(x, y - 1) & STEP_DOWN);
        bool corner = (x == 0 || x == size_.width) && (y == 0 || y == size_.height);
        if (steps >= 3 || corner) mark(x, y) |= IS_NODE;
      }
    }
  }

  // Takes the step from (x, y) if there is one that was not followed yet.
  bool take(int x, int y, int direction) {
    GridMark step = direction == RIGHT || direction == LEFT ? STEP_RIGHT : STEP_DOWN;
    if (direction == LEFT) x--;
    if (direction == UP) y--;
    if (x < 0 || y < 0) return false;
    if (!(mark(x, y) & step)) return false;
    mark(x, y) &= ~step;
    return true;
  }

  Sides sides_of(int x, int y, int direction) const {
    const i32 above_left = region(x - 1, y - 1), above_right = region(x, y - 1);
    const i32 below_left = region(x - 1, y), below_right = region(x, y);
    switch (static_cast<Direction>(direction)) {
      case RIGHT: return {above_right, below_right};
      case DOWN: return {below_right, below_left};
      case LEFT: return {below_left, above_left};
      case UP: return {above_left, above_right};
      case DIRECTIONS: break;
    }
    __builtin_unreachable();
  }

  void follow_all(int starting_at) {
    for (int y = 0; y < grid_.height; y++) {
      for (int x = 0; x < grid_.width; x++) {
        if (!(mark(x, y) & starting_at)) continue;
        for (int direction = 0; direction < DIRECTIONS; direction++) {
          if (take(x, y, direction)) follow({x, y}, direction, starting_at != IS_NODE);
        }
      }
    }
  }

  void follow(GridPoint start, int direction, bool closed) {
    Sides sides = sides_of(start.x, start.y, direction);
    GridPoint at = {start.x + STEP_X[direction], start.y + STEP_Y[direction]};
    path_.assign({start, at});
    while (!(mark(at.x, at.y) & IS_NODE) && !(at.x == start.x && at.y == start.y)) {
      int next = 0;
      while (next < DIRECTIONS && !take(at.x, at.y, next)) next++;
      if (next == DIRECTIONS) break;
      at = {at.x + STEP_X[next], at.y + STEP_Y[next]};
      path_.push_back(at);
    }
    add_arc(sides, closed);
  }

  // Points go halfway along the steps, which smooths the stairs, and on long borders only on every
  // other step.
  void add_arc(Sides sides, bool closed) {
    const int steps = static_cast<int>(path_.size()) - 1;
    Arc arc{sides, closed && !sides.is_frame(), {}};
    if (sides.is_frame()) {
      arc.points = {node(path_.front()), node(path_.back())};
    } else if (closed) {
      for (int i = 0; i < steps; i += steps >= 12 ? 2 : 1) arc.points.push_back(halfway(i));
      arc.points.push_back(arc.points[0]);
    } else {
      i32 first = node(path_.front()), last = node(path_.back());
      arc.points.push_back(first);
      if (steps >= 5) {
        for (int i = 1; i < steps - 1; i += 2) arc.points.push_back(halfway(i));
      } else if (steps >= 3) {
        arc.points.push_back(halfway(steps / 2));
      }
      arc.points.push_back(last);
    }
    map_.arcs.push_back(std::move(arc));
  }

  i32 add_point(f64 x, f64 y) {
    map_.mesh.points.push_back({x, y});
    return static_cast<i32>(map_.mesh.points.size()) - 1;
  }
  i32 halfway(int step) {
    GridPoint a = path_[step], b = path_[step + 1];
    return add_point((a.x + b.x) / 2.0, (a.y + b.y) / 2.0);
  }
  i32 node(GridPoint at) {
    auto [found, is_new] = nodes_.try_emplace(static_cast<i32>(grid_.at(at.x, at.y)), 0);
    if (is_new) found->second = add_point(at.x, at.y);
    return found->second;
  }

  void finish() {
    for (Point p : map_.mesh.points) {
      map_.freedom.push_back({p.x == 0 || p.x == size_.width ? 0. : 1.,
                              p.y == 0 || p.y == size_.height ? 0. : 1.});
    }
    for (const Arc &arc : map_.arcs) {
      const std::vector<i32> &points = arc.points;
      const std::size_t count = points.size();
      for (std::size_t i = 0; i + 1 < count; i++) {
        map_.mesh.edges.push_back({points[i], points[i + 1], arc.sides});
      }
      if (arc.sides.is_frame()) continue;
      for (std::size_t i = 0; i + 2 < count; i++) {
        map_.bends.push_back({points[i], points[i + 1], points[i + 2]});
      }
      if (arc.closed) map_.bends.push_back({points[count - 2], points[0], points[1]});
    }
  }

  Size size_;
  const Regions &regions_;
  Size grid_;
  std::vector<std::uint8_t> marks_;
  std::vector<GridPoint> path_;           // the border being followed
  std::unordered_map<i32, i32> nodes_;    // grid point to point of the mesh
  BorderMap map_;
};

}  // namespace

BorderMap map_borders(Size size, const Regions &regions) {
  return Tracker(size, regions).track();
}
