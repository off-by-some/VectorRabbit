#include "outlines.hpp"

#include <unordered_map>
#include <utility>

#include "fitting.hpp"
#include "network.hpp"
#include "polish.hpp"

namespace {

// The curves as outlines that share the nodes they meet at.
Network join(const BorderMap &map, std::vector<Curves> curves, Scale scale) {
  Network network;
  std::vector<Point> &nodes = network.nodes;
  std::unordered_map<i32, i32> node_of_point;
  auto node = [&](i32 point) {
    auto [found, is_new] = node_of_point.emplace(point, static_cast<i32>(nodes.size()));
    if (is_new) {
      nodes.push_back(scale(map.mesh.points[point]));
      network.node_freedom.push_back(map.freedom[point]);
    }
    return found->second;
  };
  for (std::size_t i = 0; i < map.arcs.size(); i++) {
    const Arc &arc = map.arcs[i];
    for (Bezier &b : curves[i]) {
      b = {scale(b.start), scale(b.start_handle), scale(b.end_handle), scale(b.end)};
    }
    Outline outline{arc.sides, arc.closed, -1, -1, to_chain(curves[i], arc.closed)};
    if (!arc.closed) {
      outline.first_node = node(arc.points.front());
      outline.last_node = node(arc.points.back());
    }
    align_handles(outline, nodes);
    network.outlines.push_back(std::move(outline));
  }
  return network;
}

}  // namespace

Outlines draw_outlines(const BorderMap &map, Scale scale, const Slants &slants,
                       const OutlineOptions &options, Rendering &rendering) {
  Network network = join(map, fit_curves(map, options.curve_tolerance), scale);
  polish(network, rendering, slants, options);
  Outlines outlines{{}, draw(network.outlines, network.nodes).mesh};
  for (const Outline &outline : network.outlines) {
    outlines.curves.push_back(to_curves(outline, network.nodes));
  }
  return outlines;
}
