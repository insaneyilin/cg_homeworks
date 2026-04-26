#include "polygon_raster.hpp"

#include <algorithm>
#include <cmath>

namespace poissonedit {
namespace {

bool point_in_polygon(double px, double py,
                      const std::vector<std::pair<int, int>>& poly) {
  bool inside = false;
  const int n = static_cast<int>(poly.size());
  for (int i = 0, j = n - 1; i < n; j = i++) {
    const double xi =
        static_cast<double>(poly[static_cast<std::size_t>(i)].first);
    const double yi =
        static_cast<double>(poly[static_cast<std::size_t>(i)].second);
    const double xj =
        static_cast<double>(poly[static_cast<std::size_t>(j)].first);
    const double yj =
        static_cast<double>(poly[static_cast<std::size_t>(j)].second);
    const bool intersect =
        ((yi > py) != (yj > py)) &&
        (px < (xj - xi) * (py - yi) / std::max(1e-20, (yj - yi)) + xi);
    if (intersect) {
      inside = !inside;
    }
  }
  return inside;
}

}  // namespace

void rasterize_polygon_fill(const std::vector<std::pair<int, int>>& vertices,
                            int w, int h, std::vector<std::uint8_t>* mask_out) {
  if (!mask_out || w <= 0 || h <= 0) {
    return;
  }
  mask_out->assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h),
                   0);
  if (vertices.size() < 3U) {
    return;
  }
  int min_x = w;
  int min_y = h;
  int max_x = 0;
  int max_y = 0;
  for (const auto& p : vertices) {
    min_x = std::min(min_x, p.first);
    min_y = std::min(min_y, p.second);
    max_x = std::max(max_x, p.first);
    max_y = std::max(max_y, p.second);
  }
  min_x = std::max(0, min_x);
  min_y = std::max(0, min_y);
  max_x = std::min(w - 1, max_x);
  max_y = std::min(h - 1, max_y);
  for (int y = min_y; y <= max_y; ++y) {
    for (int x = min_x; x <= max_x; ++x) {
      if (point_in_polygon(static_cast<double>(x) + 0.5,
                           static_cast<double>(y) + 0.5, vertices)) {
        (*mask_out)[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                    static_cast<std::size_t>(x)] = 1;
      }
    }
  }
}

}  // namespace poissonedit
