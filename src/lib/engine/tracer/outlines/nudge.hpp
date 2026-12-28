#pragma once

#include "network.hpp"

// Moves everything in the network one step to where the pixels want it, all at once. `drawing` is
// of this network, and the last one that `rendering` compared, with its error traced back. With
// `only`, a yes or no for each outline, just those count, but their nodes still move.
void nudge(Network &network, const Drawing &drawing, const Rendering &rendering,
           const Slants &slants, const Mask *only);
