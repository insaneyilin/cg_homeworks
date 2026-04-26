#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace param06 {

struct RgbImage {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> pixels_rgb;
};

bool LoadBmp24(const std::string& path, RgbImage* out_img, std::string* out_error);

}  // namespace param06
