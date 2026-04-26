#pragma once

#include <imgui.h>

#include "image.hpp"

namespace framework2d {

// GPU texture view for an Image. Call upload() each frame (or after pixels
// change) only when an OpenGL context is current.
class ImageView {
 public:
  explicit ImageView(const Image* source = nullptr);
  ~ImageView();

  ImageView(const ImageView&) = delete;
  ImageView& operator=(const ImageView&) = delete;
  ImageView(ImageView&& other) noexcept;
  ImageView& operator=(ImageView&& other) noexcept;

  void set_source(const Image* img) { source_ = img; }

  const Image* source() const { return source_; }

  void upload();
  // Draw with ImGui. If size is zero, uses image pixel dimensions.
  void draw_imgui(ImVec2 display_size = ImVec2(0.0F, 0.0F)) const;

  unsigned int texture_id() const { return tex_; }
  ImVec2 image_size() const;

 private:
  void destroy_texture();
  void reallocate_if_needed(int w, int h);

  const Image* source_ = nullptr;
  unsigned int tex_ = 0;
  int tex_w_ = 0;
  int tex_h_ = 0;
};

}  // namespace framework2d
