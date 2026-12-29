// The borders between the regions, as one planar map: each border is there once, and
// regions on either side share it, so moving it can never open a gap. Then those borders are moved
// until a drawing of them looks like the picture.
#pragma once

#include <vector>

#include "fills/fills.hpp"
#include "geometry.hpp"
#include "rendering/rendering.hpp"
#include "segmentation/segmentation.hpp"

// One border, from a node to a node, or closed around a region with no node on the way. Nodes are
// where three regions or more meet, and the corners of the picture. A closed one repeats its first
// point at the end.
struct Arc {
  Sides sides;
  bool closed;
  std::vector<i32> points;
};

struct Bend {  // three points in a row on a border
  i32 before, at, after;
};

struct BorderMap {
  Mesh mesh;
  std::vector<Freedom> freedom;  // per point: those on the edge of the picture stay on it
  std::vector<Arc> arcs;
  std::vector<Bend> bends;
};

BorderMap map_borders(Size size, const Regions &regions);

// Moves the points of the map, and finds the colors and the blur that go with them. Borders stay
// smooth, and close to where the pixels put them.
void relax_borders(BorderMap &map, Rendering &rendering, const Slants &slants);
