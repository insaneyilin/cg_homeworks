#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace framework2d {
class Image;
}

namespace poissonedit {

struct PoissonOptions {
  enum class GradientMode { kImporting, kMixing };
  enum class DomainMode { kRect, kPolygon };

  GradientMode gradient = GradientMode::kImporting;
  DomainMode domain = DomainMode::kRect;
  // Destination polygon in pixel coordinates (caller maps from source poly by
  // translating bbox). Used when domain == kPolygon; >= 3 vertices in dest.
  std::vector<std::pair<int, int>> polygon_dest_px;
};

// Rectangular seamless clone: src_rect top-left (src_x, src_y); same-size
// dst_rect (dst_x, dst_y); size (rw, rh). Options select importing vs mixing
// gradients; domain must be kRect (polygon ignored).
bool poisson_seamless_clone(const framework2d::Image& source,
                            const framework2d::Image& dest, int src_x,
                            int src_y, int dst_x, int dst_y, int rw, int rh,
                            const PoissonOptions& opts, framework2d::Image& out,
                            std::string* out_error, double* out_solve_ms);

}  // namespace poissonedit
