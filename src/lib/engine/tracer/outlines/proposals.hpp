// Simpler versions of an outline. They may be careless: the pixels decide which are used.
#pragma once

#include <optional>
#include <variant>

#include "network.hpp"

// Cuts an outline into pieces that are nearly straight, and draws those again.
struct Redraw {
  enum class Pieces {
    Lines,   // a straight line for every piece
    Mixed,   // lines for the long ones, curves over the short ones
    Curves,  // curves only, with corners where pieces meet at a sharp angle
  };
  Pieces pieces;
  f64 wobble;                  // how far from straight a piece may be, in pixels
  f64 curve_tolerance = .12;   // how far curves may be from the outline, in pixels
  int fewest_pieces = 3;       // of a closed outline
  std::optional<f64> longest = {};  // if given, only for closed outlines up to this length
};
using Proposal = std::variant<Round::Kind, Redraw>;

// Nothing if this outline has no such version.
std::optional<Outline> propose(const Outline &outline, const std::vector<Point> &nodes,
                               const Proposal &proposal);
