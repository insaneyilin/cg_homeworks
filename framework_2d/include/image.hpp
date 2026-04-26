#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace framework2d {

// CPU-side RGB/RGBA raster. Row-major, 8 bits per channel.
class Image {
 public:
  Image() = default;
  Image(int width, int height, int channels);

  static Image load(const std::string& path, int desired_channels = 0);
  void save_png(const std::string& path) const;

  // Fill with a solid RGBA color (channels must be 3 or 4).
  static Image solid(int width, int height, int channels, std::uint8_t r,
                     std::uint8_t g, std::uint8_t b, std::uint8_t a = 255);

  int width() const noexcept { return w_; }
  int height() const noexcept { return h_; }
  int channels() const noexcept { return c_; }

  std::uint8_t* data() noexcept { return data_.get(); }
  const std::uint8_t* data() const noexcept { return data_.get(); }

  std::size_t byte_size() const noexcept {
    return static_cast<std::size_t>(w_) * static_cast<std::size_t>(h_) *
           static_cast<std::size_t>(c_);
  }

  std::uint8_t* pixel(int x, int y);
  const std::uint8_t* pixel(int x, int y) const;

  Image clone() const;

  Image(const Image&);
  Image& operator=(const Image&);
  Image(Image&&) noexcept = default;
  Image& operator=(Image&&) noexcept = default;

 private:
  int w_ = 0;
  int h_ = 0;
  int c_ = 0;
  std::unique_ptr<std::uint8_t[]> data_;
};

}  // namespace framework2d
