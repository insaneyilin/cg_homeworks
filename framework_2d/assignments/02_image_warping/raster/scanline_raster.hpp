#pragma once

#include <functional>
#include <vector>

#include "vec2.hpp"

namespace imagewarp {

struct Triangle2D {
  Vec2 a{};
  Vec2 b{};
  Vec2 c{};
};

// True if p is inside or on the boundary of triangle (a,b,c) (CCW or CCW
// irrelevant for inside test with consistent orientation).
bool point_in_triangle(Vec2 p, Vec2 a, Vec2 b, Vec2 c);

// Enumerate pixel centers (ix+0.5, iy+0.5) inside triangle using scanline
// active-edge logic. Callback receives pixel integer coords (ix, iy).
void rasterize_triangle_scanline(const Triangle2D& tri,
                                 std::function<void(int ix, int iy)> fn);

}  // namespace imagewarp
