// Smooth curves through the points of every border, with corners where it turns sharply.
#pragma once

#include <span>
#include <vector>

#include "outlines.hpp"

// Adds curves through the points, no further from them than `tolerance`. They leave the first
// point in direction `leaving`, and the last one in direction `returning`, which points back.
void fit_smooth(std::span<const Point> points, Point leaving, Point returning, f64 tolerance,
                Curves &out);

// The curves of every arc of the map.
std::vector<Curves> fit_curves(const BorderMap &map, f64 tolerance);
