#include "mesh_warp.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "image.hpp"
#include "image_sampler.hpp"
#include "scanline_raster.hpp"
#include "warper.hpp"

namespace imagewarp {

namespace {

void barycentric_weights(Vec2 p, Vec2 a, Vec2 b, Vec2 c, float* u, float* v,
                         float* w) {
  const Vec2 v0 = b - a;
  const Vec2 v1 = c - a;
  const Vec2 v2 = p - a;
  const float d00 = dot(v0, v0);
  const float d01 = dot(v0, v1);
  const float d11 = dot(v1, v1);
  const float d20 = dot(v2, v0);
  const float d21 = dot(v2, v1);
  const float denom = d00 * d11 - d01 * d01;
  if (std::fabs(denom) < 1e-12F) {
    *u = *v = *w = 1.0F / 3.0F;
    return;
  }
  *v = (d11 * d20 - d01 * d21) / denom;
  *w = (d00 * d21 - d01 * d20) / denom;
  *u = 1.0F - *v - *w;
}

}  // namespace

void MeshWarp::resize_grid(int image_w, int image_h, int grid_nx, int grid_ny) {
  img_w = image_w;
  img_h = image_h;
  nx = std::max(1, grid_nx);
  ny = std::max(1, grid_ny);
  const int nv = (nx + 1) * (ny + 1);
  out_pos.resize(static_cast<std::size_t>(nv));
  src_pos.resize(static_cast<std::size_t>(nv));
  for (int j = 0; j <= ny; ++j) {
    const float fy = image_h > 1 ? static_cast<float>(j) *
                                       static_cast<float>(image_h - 1) /
                                       static_cast<float>(ny)
                                 : 0.0F;
    for (int i = 0; i <= nx; ++i) {
      const float fx = image_w > 1 ? static_cast<float>(i) *
                                         static_cast<float>(image_w - 1) /
                                         static_cast<float>(nx)
                                   : 0.0F;
      const int idx = index(i, j);
      out_pos[static_cast<std::size_t>(idx)] = {fx, fy};
      src_pos[static_cast<std::size_t>(idx)] = {fx, fy};
    }
  }
}

void MeshWarp::refresh_sources_from_warper(const IWarper& warper) {
  const int nv = static_cast<int>(out_pos.size());
  for (int k = 0; k < nv; ++k) {
    src_pos[static_cast<std::size_t>(k)] =
        warper.backward(out_pos[static_cast<std::size_t>(k)]);
  }
}

void MeshWarp::rasterize_to_image(const framework2d::Image& src,
                                  framework2d::Image& dst) const {
  if (src.width() != dst.width() || src.height() != dst.height() ||
      src.channels() != dst.channels()) {
    return;
  }
  const int w = dst.width();
  const int h = dst.height();
  const int c = dst.channels();
  std::memset(dst.data(), 0, dst.byte_size());

  auto draw_tri = [&](Vec2 o0, Vec2 o1, Vec2 o2, Vec2 s0, Vec2 s1, Vec2 s2) {
    Triangle2D tri{o0, o1, o2};
    rasterize_triangle_scanline(tri, [&](int ix, int iy) {
      if (ix < 0 || iy < 0 || ix >= w || iy >= h) {
        return;
      }
      const Vec2 p{static_cast<float>(ix) + 0.5F,
                   static_cast<float>(iy) + 0.5F};
      float bu = 0.0F;
      float bv = 0.0F;
      float bw = 0.0F;
      barycentric_weights(p, o0, o1, o2, &bu, &bv, &bw);
      const Vec2 src_uv = s0 * bu + s1 * bv + s2 * bw;
      float rgba[4] = {};
      sample_bilinear(src, src_uv.x, src_uv.y, rgba);
      std::uint8_t* px = dst.pixel(ix, iy);
      px[0] = static_cast<std::uint8_t>(std::clamp(rgba[0], 0.0F, 255.0F));
      px[1] = static_cast<std::uint8_t>(std::clamp(rgba[1], 0.0F, 255.0F));
      px[2] = static_cast<std::uint8_t>(std::clamp(rgba[2], 0.0F, 255.0F));
      if (c >= 4) {
        px[3] = static_cast<std::uint8_t>(std::clamp(rgba[3], 0.0F, 255.0F));
      }
    });
  };

  for (int j = 0; j < ny; ++j) {
    for (int i = 0; i < nx; ++i) {
      const Vec2 o00 = out_pos[static_cast<std::size_t>(index(i, j))];
      const Vec2 o10 = out_pos[static_cast<std::size_t>(index(i + 1, j))];
      const Vec2 o01 = out_pos[static_cast<std::size_t>(index(i, j + 1))];
      const Vec2 o11 = out_pos[static_cast<std::size_t>(index(i + 1, j + 1))];
      const Vec2 s00 = src_pos[static_cast<std::size_t>(index(i, j))];
      const Vec2 s10 = src_pos[static_cast<std::size_t>(index(i + 1, j))];
      const Vec2 s01 = src_pos[static_cast<std::size_t>(index(i, j + 1))];
      const Vec2 s11 = src_pos[static_cast<std::size_t>(index(i + 1, j + 1))];
      draw_tri(o00, o10, o11, s00, s10, s11);
      draw_tri(o00, o11, o01, s00, s11, s01);
    }
  }
}

}  // namespace imagewarp
