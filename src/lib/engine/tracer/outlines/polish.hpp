// What the pixels support. The outlines so far are free-hand. Here they are measured against the
// original pixels, and a simpler outline (a line, a sharp corner, a circle, an ellipse) takes their
// place only when those pixels support it, so a shape that only looks round stays as it is.
#pragma once

#include "network.hpp"

// Changes the outlines, and leaves `rendering` with the colors, areas and blur that go with them.
void polish(Network &network, Rendering &rendering, const Slants &slants,
            const OutlineOptions &options);
