// Ways to say the same with fewer segments: a few in a row become one, or a knot becomes smooth.
// They may be careless: the pixels decide which are used.
#pragma once

#include <vector>

#include "network.hpp"

struct Join {
  // A flowing curve goes on smoothly from its neighbors, where it nearly does already.
  enum class Into { Curve, FlowingCurve, Line, SmoothKnot };
  Into into;
  std::size_t first, count;  // segments, going on past the end of a closed chain; 0 at a knot
  f64 off;                   // pixels it moves the outline at most

  // How many segments from the first on it can move: also the one after it.
  std::size_t reach() const { return count + 1; }
};

// Those that move the outline by less than half a pixel, best first.
std::vector<Join> find_joins(const Outline &outline, const std::vector<Point> &nodes);

struct Joined {
  Outline outline;
  std::vector<std::size_t> kept;   // per new knot, the old one
  std::vector<std::size_t> where;  // per join, the new segment, or the one after the smooth knot
};
// The joins must not overlap.
Joined apply_joins(const Outline &outline, const std::vector<Point> &nodes,
                   const std::vector<Join> &joins);
