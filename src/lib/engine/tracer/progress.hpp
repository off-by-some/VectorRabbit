#pragma once

#include "geometry.hpp"

// What the tracer is doing. The numbers are the places in STAGES, in ../trace.ts.
enum class Stage : int {
  Preparing = 0,
  FindingShapes = 1,
  DrawingCurves = 2,
  CheckingEdges = 3,
  MatchingColors = 4,
};

// Tells the page how far a stage is, 0 to 1. Whoever runs the tracer defines it: see ../engine.cpp.
void report(Stage stage, f64 part);
