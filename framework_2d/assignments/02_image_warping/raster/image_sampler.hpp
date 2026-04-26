#pragma once

#include "vec2.hpp"

namespace framework2d {
class Image;
}

namespace imagewarp {

// Bilinear sampling with clamp-to-edge. Works for 3 or 4 channel images.
void sample_bilinear(const framework2d::Image& img, float x, float y,
                     float out_rgba[4]);

}  // namespace imagewarp
