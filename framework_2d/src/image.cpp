#include "image.hpp"

#include <cstring>
#include <stdexcept>

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#ifdef __clang__
#pragma clang diagnostic pop
#endif

namespace framework2d {

namespace {
void require_dims(int w, int h, int c) {
  if (w <= 0 || h <= 0 || (c != 1 && c != 3 && c != 4)) {
    throw std::invalid_argument("Invalid image dimensions or channel count");
  }
}
}  // namespace

Image::Image(int width, int height, int channels)
    : w_(width), h_(height), c_(channels) {
  require_dims(w_, h_, c_);
  data_ = std::make_unique<std::uint8_t[]>(byte_size());
  std::memset(data_.get(), 0, byte_size());
}

Image::Image(const Image& other) : w_(other.w_), h_(other.h_), c_(other.c_) {
  if (other.data_) {
    data_ = std::make_unique<std::uint8_t[]>(other.byte_size());
    std::memcpy(data_.get(), other.data_.get(), other.byte_size());
  }
}

Image& Image::operator=(const Image& other) {
  if (this == &other) return *this;
  w_ = other.w_;
  h_ = other.h_;
  c_ = other.c_;
  if (!other.data_) {
    data_.reset();
    return *this;
  }
  data_ = std::make_unique<std::uint8_t[]>(other.byte_size());
  std::memcpy(data_.get(), other.data_.get(), other.byte_size());
  return *this;
}

Image Image::load(const std::string& path, int desired_channels) {
  int w = 0, h = 0, c = 0;
  stbi_uc* raw = stbi_load(path.c_str(), &w, &h, &c,
                           desired_channels > 0 ? desired_channels : 0);
  if (!raw) {
    throw std::runtime_error(std::string("Failed to load image: ") + path +
                             " - " + stbi_failure_reason());
  }
  const int out_c = desired_channels > 0 ? desired_channels : c;
  Image img;
  img.w_ = w;
  img.h_ = h;
  img.c_ = out_c;
  const std::size_t n = static_cast<std::size_t>(w) *
                        static_cast<std::size_t>(h) *
                        static_cast<std::size_t>(out_c);
  img.data_ = std::make_unique<std::uint8_t[]>(n);
  std::memcpy(img.data_.get(), raw, n);
  stbi_image_free(raw);
  return img;
}

void Image::save_png(const std::string& path) const {
  if (!data_) throw std::logic_error("save_png: empty image");
  require_dims(w_, h_, c_);
  if (!stbi_write_png(path.c_str(), w_, h_, c_, data_.get(), w_ * c_)) {
    throw std::runtime_error("save_png: stbi_write_png failed for " + path);
  }
}

Image Image::solid(int width, int height, int channels, std::uint8_t r,
                   std::uint8_t g, std::uint8_t b, std::uint8_t a) {
  require_dims(width, height, channels);
  Image img(width, height, channels);
  std::uint8_t px[4] = {r, g, b, a};
  const int nch = channels;
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      std::uint8_t* p = img.pixel(x, y);
      for (int k = 0; k < nch; ++k) p[k] = px[k];
    }
  }
  return img;
}

std::uint8_t* Image::pixel(int x, int y) {
  if (x < 0 || x >= w_ || y < 0 || y >= h_)
    throw std::out_of_range("pixel out of bounds");
  return data_.get() +
         (static_cast<std::size_t>(y) * static_cast<std::size_t>(w_) +
          static_cast<std::size_t>(x)) *
             static_cast<std::size_t>(c_);
}

const std::uint8_t* Image::pixel(int x, int y) const {
  if (x < 0 || x >= w_ || y < 0 || y >= h_)
    throw std::out_of_range("pixel out of bounds");
  return data_.get() +
         (static_cast<std::size_t>(y) * static_cast<std::size_t>(w_) +
          static_cast<std::size_t>(x)) *
             static_cast<std::size_t>(c_);
}

Image Image::clone() const { return Image(*this); }

}  // namespace framework2d
