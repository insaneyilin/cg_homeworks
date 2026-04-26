#include "sampler.hpp"

#include <algorithm>
#include <cmath>

namespace poissonedit {
namespace {

float clampf(float v, float lo, float hi) {
  return std::max(lo, std::min(hi, v));
}

}  // namespace

void sample_bilinear(const framework2d::Image& img, float x, float y,
                     float r_g_b_a[4]) {
  const int w = img.width();
  const int h = img.height();
  const int c = img.channels();
  if (w <= 0 || h <= 0 || (c != 3 && c != 4)) {
    r_g_b_a[0] = r_g_b_a[1] = r_g_b_a[2] = 0.0F;
    r_g_b_a[3] = 0.0F;
    return;
  }

  x = clampf(x, 0.0F, static_cast<float>(w - 1));
  y = clampf(y, 0.0F, static_cast<float>(h - 1));

  const int x0 = static_cast<int>(std::floor(x));
  const int y0 = static_cast<int>(std::floor(y));
  const int x1 = std::min(x0 + 1, w - 1);
  const int y1 = std::min(y0 + 1, h - 1);
  const float tx = x - static_cast<float>(x0);
  const float ty = y - static_cast<float>(y0);

  auto ch = [&](int xi, int yi, int ch_idx) -> float {
    return static_cast<float>(
        img.pixel(xi, yi)[static_cast<std::size_t>(ch_idx)]);
  };

  for (int k = 0; k < 3; ++k) {
    const float v00 = ch(x0, y0, k);
    const float v10 = ch(x1, y0, k);
    const float v01 = ch(x0, y1, k);
    const float v11 = ch(x1, y1, k);
    const float a = v00 * (1.0F - tx) + v10 * tx;
    const float b = v01 * (1.0F - tx) + v11 * tx;
    r_g_b_a[k] = a * (1.0F - ty) + b * ty;
  }
  if (c >= 4) {
    const float v00 = ch(x0, y0, 3);
    const float v10 = ch(x1, y0, 3);
    const float v01 = ch(x0, y1, 3);
    const float v11 = ch(x1, y1, 3);
    const float a = v00 * (1.0F - tx) + v10 * tx;
    const float b = v01 * (1.0F - tx) + v11 * tx;
    r_g_b_a[3] = a * (1.0F - ty) + b * ty;
  } else {
    r_g_b_a[3] = 255.0F;
  }
}

}  // namespace poissonedit
