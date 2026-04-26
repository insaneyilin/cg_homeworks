#pragma once

#include "image.hpp"

namespace poissonedit {

// Bilinear sampling with clamp-to-edge. out_rgba[0..2] in [0, 255] float, alpha
// for c==4.
void sample_bilinear(const framework2d::Image& img, float x, float y,
                     float r_g_b_a[4]);

}  // namespace poissonedit
