// Limiting a picture to the colors of a palette.
#pragma once

#include <vector>

#include "regions.hpp"
#include "segmentation.hpp"

// Gives every region the ink that fits it, and joins neighbors with the same one. `see_through`
// marks regions to leave out; empty when there are none. `price` is that of one pixel of border.
std::vector<InkIndex> match_palette(const Evidence &evidence, Regions &regions,
                                    const std::vector<Ink> &inks, const Mask &see_through,
                                    f64 price);
