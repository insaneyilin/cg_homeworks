#include "texture_bmp.hpp"

#include <fstream>

namespace param06 {
namespace {

template <typename T>
bool ReadBinary(std::ifstream* in, T* out) {
  in->read(reinterpret_cast<char*>(out), static_cast<std::streamsize>(sizeof(T)));
  return static_cast<bool>(*in);
}

}  // namespace

bool LoadBmp24(const std::string& path, RgbImage* out_img, std::string* out_error) {
  if (out_img == nullptr) {
    if (out_error != nullptr) {
      *out_error = "Output image pointer is null.";
    }
    return false;
  }
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    if (out_error != nullptr) {
      *out_error = "Cannot open BMP file: " + path;
    }
    return false;
  }

  std::uint16_t bf_type = 0;
  std::uint32_t bf_size = 0;
  std::uint16_t bf_reserved1 = 0;
  std::uint16_t bf_reserved2 = 0;
  std::uint32_t bf_off_bits = 0;
  if (!ReadBinary(&in, &bf_type) || !ReadBinary(&in, &bf_size) ||
      !ReadBinary(&in, &bf_reserved1) || !ReadBinary(&in, &bf_reserved2) ||
      !ReadBinary(&in, &bf_off_bits)) {
    if (out_error != nullptr) {
      *out_error = "Failed to read BMP file header.";
    }
    return false;
  }
  if (bf_type != 0x4D42U) {
    if (out_error != nullptr) {
      *out_error = "BMP signature mismatch.";
    }
    return false;
  }

  std::uint32_t bi_size = 0;
  std::int32_t bi_width = 0;
  std::int32_t bi_height = 0;
  std::uint16_t bi_planes = 0;
  std::uint16_t bi_bit_count = 0;
  std::uint32_t bi_compression = 0;
  std::uint32_t bi_size_image = 0;
  std::int32_t bi_x_pels = 0;
  std::int32_t bi_y_pels = 0;
  std::uint32_t bi_clr_used = 0;
  std::uint32_t bi_clr_important = 0;
  if (!ReadBinary(&in, &bi_size) || !ReadBinary(&in, &bi_width) || !ReadBinary(&in, &bi_height) ||
      !ReadBinary(&in, &bi_planes) || !ReadBinary(&in, &bi_bit_count) ||
      !ReadBinary(&in, &bi_compression) || !ReadBinary(&in, &bi_size_image) ||
      !ReadBinary(&in, &bi_x_pels) || !ReadBinary(&in, &bi_y_pels) ||
      !ReadBinary(&in, &bi_clr_used) || !ReadBinary(&in, &bi_clr_important)) {
    if (out_error != nullptr) {
      *out_error = "Failed to read BMP info header.";
    }
    return false;
  }

  if (bi_size < 40U || bi_planes != 1U || bi_bit_count != 24U || bi_compression != 0U) {
    if (out_error != nullptr) {
      *out_error = "Only uncompressed 24-bit BMP is supported.";
    }
    return false;
  }
  if (bi_width <= 0 || bi_height == 0) {
    if (out_error != nullptr) {
      *out_error = "Invalid BMP dimensions.";
    }
    return false;
  }

  const int width = bi_width;
  const int height = (bi_height > 0) ? bi_height : -bi_height;
  const bool bottom_up = (bi_height > 0);
  const std::size_t row_bytes = static_cast<std::size_t>(width) * 3U;
  const std::size_t row_padded = (row_bytes + 3U) & ~3U;

  in.seekg(static_cast<std::streamoff>(bf_off_bits), std::ios::beg);
  if (!in) {
    if (out_error != nullptr) {
      *out_error = "Failed to seek to BMP pixel data.";
    }
    return false;
  }

  RgbImage img;
  img.width = width;
  img.height = height;
  img.pixels_rgb.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3U);
  std::vector<std::uint8_t> row(row_padded, 0U);
  for (int y = 0; y < height; ++y) {
    in.read(reinterpret_cast<char*>(row.data()), static_cast<std::streamsize>(row_padded));
    if (!in) {
      if (out_error != nullptr) {
        *out_error = "Failed to read BMP pixel row.";
      }
      return false;
    }
    const int dst_y = bottom_up ? (height - 1 - y) : y;
    for (int x = 0; x < width; ++x) {
      const std::size_t src = static_cast<std::size_t>(x) * 3U;
      const std::size_t dst =
          (static_cast<std::size_t>(dst_y) * static_cast<std::size_t>(width) +
           static_cast<std::size_t>(x)) *
          3U;
      img.pixels_rgb[dst] = row[src + 2U];
      img.pixels_rgb[dst + 1U] = row[src + 1U];
      img.pixels_rgb[dst + 2U] = row[src];
    }
  }
  *out_img = std::move(img);
  if (out_error != nullptr) {
    out_error->clear();
  }
  return true;
}

}  // namespace param06
