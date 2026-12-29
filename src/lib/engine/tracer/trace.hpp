// Bitmap in, SVG out. This only composes the modules beside it. Each is a folder, and the header
// with the folder's name is its interface: what else is in there is its own business.
//
//   picture        pixels, colors, and what is see-through
//   segmentation   finds the shapes: pixels merge while a border costs more than the colors it
//                  keeps apart
//   borders        turns the borders between them into one planar map, and moves them until a
//                  drawing of the map looks like the picture
//   outlines       fits curves, measures them against the original pixels, and simplifies where
//                  those agree
//   fills          joins the bands of smooth shading into gradients, and takes the backdrop out
//                  of see-through colors
//   rendering      the drawing that borders and outlines are measured with
//   svg            writes it all down
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "geometry.hpp"
#include "picture/picture.hpp"

struct Request {
  std::vector<std::uint8_t> pixels;  // red, green, blue and alpha for each
  Size size;
  f64 detail;      // 1 is normal, and more finds smaller and fainter shapes
  f64 max_pixels;  // to work on: a small picture is enlarged up to this, a large one shrunk
  PictureKind kind;
  std::vector<std::uint8_t> palette;  // the only colors to use, as for read_palette; or empty
  // From an earlier result for the same picture, detail and max_pixels, to skip finding shapes.
  // Labels for another working size are ignored.
  std::vector<i32> labels;
};

struct Traced {
  std::string svg;
  std::vector<i32> labels;  // the region of every pixel worked on, before any palette
  int shapes;               // in the SVG
};

// Takes the request by value, so that the pixels can be let go as soon as they are read.
Traced trace(Request request);
