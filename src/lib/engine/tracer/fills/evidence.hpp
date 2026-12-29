// Whether pixels are one gradient, or other colors that only look like one.
//
// Explanations compete for the same pixels: the colors that were found so far, flat steps along any
// direction, and a gradient along it. The one that says most with least wins, by the Bayesian
// information criterion, as in ../outlines. The burden of proof is on the gradient: against
// anything flat it has to win clearly.
#pragma once

#include <optional>
#include <vector>

#include "direction.hpp"

// How much better than anything flat a gradient has to be. This is the one dial: lower finds more
// gradients, and is fooled more often.
constexpr f64 CLEAR_WIN = 30;

// What an explanation leaves over, for every channel of every sample.
using Leftovers = std::vector<f32>;
// The part of an error that rounding to whole levels does not explain, and the squared error of
// that rounding.
f32 beyond_rounding(f64 off);
constexpr f64 ROUNDING = 1 / 12.;

struct World {  // an explanation that is there already
  Leftovers left;
  int parameters;  // how many numbers it takes
  bool is_flat;
};

struct Question {
  Samples samples;
  std::vector<World> worlds;
  std::vector<Direction> known;  // those of gradients that some of these pixels have already
};

struct Proof {
  Gradient gradient;
  Direction direction;
  int parameters;
  f64 per_vote;  // the squared error over all pixels that counts as one, in the likelihood
};

// `softness` is how many pixels an edge in this picture takes.
std::optional<Proof> prove_gradient(const Question &question, int channels, f64 softness);
