#pragma once

#include <vector>

#include "vec2.hpp"

namespace framework2d {
class Image;
}

namespace imagewarp {

class IWarper;

// Regular (nx+1)x(ny+1) grid in image pixel space. Each vertex stores output
// position (out) and corresponding source sample (src) for piecewise-linear
// backward mapping inside each triangle.
struct MeshWarp {
  int nx = 8;
  int ny = 8;
  int img_w = 0;
  int img_h = 0;
  std::vector<Vec2> out_pos;
  std::vector<Vec2> src_pos;

  void resize_grid(int image_w, int image_h, int grid_nx, int grid_ny);
  int index(int ix, int iy) const { return iy * (nx + 1) + ix; }

  // Sets src[k] = warper.backward(out[k]) for all vertices.
  void refresh_sources_from_warper(const IWarper& warper);

  // Piecewise-linear warp: for each output pixel, find triangle in out-mesh,
  // interpolate src, sample input image into dst (same size as src).
  void rasterize_to_image(const framework2d::Image& src,
                          framework2d::Image& dst) const;
};

}  // namespace imagewarp
