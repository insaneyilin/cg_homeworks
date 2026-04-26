#include "scanline_raster.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace imagewarp {

namespace {

constexpr float kEps = 1e-5F;

void intersect_horizontal(Vec2 p0, Vec2 p1, float y, std::vector<float>* xs) {
  if (std::fabs(p1.y - p0.y) < kEps) {
    return;
  }
  const float t = (y - p0.y) / (p1.y - p0.y);
  if (t < -kEps || t > 1.0F + kEps) {
    return;
  }
  const float x = p0.x + t * (p1.x - p0.x);
  xs->push_back(x);
}

}  // namespace

bool point_in_triangle(Vec2 p, Vec2 a, Vec2 b, Vec2 c) {
  const auto sign = [](Vec2 p1, Vec2 p2, Vec2 p3) {
    return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
  };
  const float d1 = sign(p, a, b);
  const float d2 = sign(p, b, c);
  const float d3 = sign(p, c, a);
  const bool neg = (d1 < -kEps) || (d2 < -kEps) || (d3 < -kEps);
  const bool pos = (d1 > kEps) || (d2 > kEps) || (d3 > kEps);
  return !(neg && pos);
}

void rasterize_triangle_scanline(const Triangle2D& tri,
                                 std::function<void(int ix, int iy)> fn) {
  const float ymin = std::min({tri.a.y, tri.b.y, tri.c.y});
  const float ymax = std::max({tri.a.y, tri.b.y, tri.c.y});
  const float xmin = std::min({tri.a.x, tri.b.x, tri.c.x});
  const float xmax = std::max({tri.a.x, tri.b.x, tri.c.x});

  const int iy0 = static_cast<int>(std::floor(ymin));
  const int iy1 = static_cast<int>(std::ceil(ymax));

  for (int iy = iy0; iy <= iy1; ++iy) {
    const float y = static_cast<float>(iy) + 0.5F;
    std::vector<float> xs;
    intersect_horizontal(tri.a, tri.b, y, &xs);
    intersect_horizontal(tri.b, tri.c, y, &xs);
    intersect_horizontal(tri.c, tri.a, y, &xs);
    if (xs.size() < 2) {
      continue;
    }
    std::sort(xs.begin(), xs.end());
    const float x_lo = xs.front();
    const float x_hi = xs.back();
    const int ix0 = static_cast<int>(std::floor(x_lo));
    const int ix1 = static_cast<int>(std::ceil(x_hi));
    for (int ix = ix0; ix <= ix1; ++ix) {
      const float x = static_cast<float>(ix) + 0.5F;
      if (x < xmin - 1.0F || x > xmax + 1.0F) {
        continue;
      }
      if (point_in_triangle(Vec2{x, y}, tri.a, tri.b, tri.c)) {
        fn(ix, iy);
      }
    }
  }
}

}  // namespace imagewarp
