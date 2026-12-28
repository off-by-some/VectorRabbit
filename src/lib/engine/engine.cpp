// The tracer as a WebAssembly module: what ./worker.ts can call, and nothing else.
//
// Calls go in this order: input_ptr, palette_ptr and labels_ptr each make room and return where to
// write; then run; then svg_ptr and the others return the result. Memory can move whenever room is
// made, so write to a pointer before asking for the next one.
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "tracer/progress.hpp"
#include "tracer/trace.hpp"

#ifdef __wasm__
#define EXPORT(name) extern "C" __attribute__((export_name(name)))
extern "C" __attribute__((import_module("env"), import_name("progress"))) void progress(
    int stage, double part);
#else  // compiled for this computer, to test or measure it
#define EXPORT(name) extern "C"
static void progress(int, double) {}
#endif

void report(Stage stage, f64 part) { progress(static_cast<int>(stage), part); }

namespace {

constexpr int MOST_INKS = 64;
constexpr std::size_t BYTES_PER_COLOR = 4;

// WebAssembly functions pass numbers only, so what is larger waits here between calls.
std::vector<std::uint8_t> input, palette;
std::vector<i32> region_labels;  // given before a run, or found by it
std::string svg;

}  // namespace

EXPORT("input_ptr") std::uint8_t *input_ptr(int bytes) {
  input.assign(bytes, 0);
  return input.data();
}

// Optional: the only colors to use.
EXPORT("palette_ptr") std::uint8_t *palette_ptr(int colors) {
  palette.assign(std::clamp(colors, 0, MOST_INKS) * BYTES_PER_COLOR, 0);
  return palette.data();
}

// Optional: labels saved from an earlier run on the same picture and settings.
EXPORT("labels_ptr") i32 *labels_ptr(int count) {
  region_labels.assign(count, 0);
  return region_labels.data();
}

// Returns the number of shapes.
EXPORT("run") int run(int width, int height, f64 detail, f64 max_pixels, int photo) {
  Traced traced = trace({
      .pixels = std::move(input),
      .size = {width, height},
      .detail = detail,
      .max_pixels = max_pixels,
      .kind = photo ? PictureKind::Photo : PictureKind::Artwork,
      .palette = palette,
      .labels = std::move(region_labels),
  });
  svg = std::move(traced.svg);
  region_labels = std::move(traced.labels);
  return traced.shapes;
}

EXPORT("labels") i32 *labels() { return region_labels.data(); }
EXPORT("labels_len") int labels_len() { return static_cast<int>(region_labels.size()); }
EXPORT("svg_ptr") const char *svg_ptr() { return svg.data(); }
EXPORT("svg_len") int svg_len() { return static_cast<int>(svg.size()); }
