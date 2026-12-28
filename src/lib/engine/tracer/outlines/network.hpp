// The outlines while they are worked on, in terms of what makes them simple.
#pragma once

#include <optional>
#include <variant>
#include <vector>

#include "outlines.hpp"

struct Handle {
  f64 angle, length;  // the angle is along the outline, also for the handle at the end
};

struct Segment {
  struct Handles {
    Handle start, end;
  };
  std::optional<Handles> handles;  // a straight line has none

  bool is_line() const { return !handles; }
};
Segment curved_segment(const Bezier &curve);

// Segments from knot to knot. The knots at the ends of an open chain are nodes that it shares with
// other outlines, so their place is kept apart, and what `knots` has for the first is not used.
struct Chain {
  std::vector<Point> knots;       // where each segment starts
  std::vector<Segment> segments;
  Mask smooth;                    // per knot: the outline goes on in the same direction
};

struct Round {
  enum class Kind { Circle, Ellipse };
  Kind kind;
  Point center;
  f64 width, height;  // half of each; the height is negative when it goes around the other way
  f64 tilt;

  Point at(f64 turn) const;
  f64 widest() const { return std::max(std::fabs(width), std::fabs(height)); }
};

struct Outline {
  Sides sides;
  bool closed;
  i32 first_node, last_node;  // when it is not closed
  std::variant<Chain, Round> shape;

  bool is_node(std::size_t knot) const {
    return !closed && (knot == 0 || knot == std::get<Chain>(shape).segments.size());
  }
  // Knots are counted up to and including the end of the last segment.
  Point knot(std::size_t i, const std::vector<Point> &nodes) const;
  bool is_smooth(std::size_t knot) const;
};

// Handles that go on from a straight line follow it, and those on both sides of a smooth knot
// line up. Needed whenever a knot, a node or a handle has moved.
void align_handles(Outline &outline, const std::vector<Point> &nodes);

Chain to_chain(const Curves &curves, bool closed);
Curves to_curves(const Outline &outline, const std::vector<Point> &nodes);

// How many numbers it takes to describe the outline. Nodes are not counted.
int count_parameters(const Outline &outline);

// Outlines, and the nodes where open ones meet.
struct Network {
  std::vector<Outline> outlines;
  std::vector<Point> nodes;
  std::vector<Freedom> node_freedom;
};

// Where on an outline an edge of a drawing lies.
struct Place {
  i32 outline, segment;
  f64 at;  // on a segment from 0 to 1, on a round shape an angle
};

// Outlines as short straight edges, in the order of the outlines.
struct Drawing {
  Mesh mesh;
  std::vector<Place> places;       // per edge
  std::vector<std::size_t> first;  // per outline its first edge, and at the end the number of edges
};
Drawing draw(const std::vector<Outline> &outlines, const std::vector<Point> &nodes);
