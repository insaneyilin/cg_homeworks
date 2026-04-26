#include "image_view.hpp"

#include <cstdint>
#include <stdexcept>

#if defined(__APPLE__)
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl3.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <GL/gl.h>
#include <windows.h>
#else
#include <GL/gl.h>
#endif

namespace framework2d {

namespace {
void gl_tex_image_rgba(int w, int h, const std::uint8_t* pixels) {
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               pixels);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}

void gl_tex_image_rgb(int w, int h, const std::uint8_t* pixels) {
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE,
               pixels);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}
}  // namespace

ImageView::ImageView(const Image* source) : source_(source) {
  glGenTextures(1, &tex_);
}

ImageView::~ImageView() { destroy_texture(); }

ImageView::ImageView(ImageView&& other) noexcept
    : source_(other.source_),
      tex_(other.tex_),
      tex_w_(other.tex_w_),
      tex_h_(other.tex_h_) {
  other.tex_ = 0;
  other.tex_w_ = other.tex_h_ = 0;
}

ImageView& ImageView::operator=(ImageView&& other) noexcept {
  if (this == &other) return *this;
  destroy_texture();
  source_ = other.source_;
  tex_ = other.tex_;
  tex_w_ = other.tex_w_;
  tex_h_ = other.tex_h_;
  other.tex_ = 0;
  other.tex_w_ = other.tex_h_ = 0;
  return *this;
}

void ImageView::destroy_texture() {
  if (tex_ != 0) {
    glDeleteTextures(1, &tex_);
    tex_ = 0;
  }
  tex_w_ = tex_h_ = 0;
}

void ImageView::reallocate_if_needed(int w, int h) {
  if (tex_ == 0) glGenTextures(1, &tex_);
  if (w != tex_w_ || h != tex_h_) {
    tex_w_ = w;
    tex_h_ = h;
  }
}

void ImageView::upload() {
  if (!source_ || !source_->data()) return;
  const int w = source_->width();
  const int h = source_->height();
  const int c = source_->channels();
  if (w <= 0 || h <= 0) return;

  reallocate_if_needed(w, h);
  glBindTexture(GL_TEXTURE_2D, tex_);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  if (c == 4) {
    gl_tex_image_rgba(w, h, source_->data());
  } else if (c == 3) {
    gl_tex_image_rgb(w, h, source_->data());
  } else {
    throw std::runtime_error(
        "ImageView::upload: only 3 or 4 channels supported");
  }
}

void ImageView::draw_imgui(ImVec2 display_size) const {
  if (!source_ || tex_ == 0) return;
  const float iw = static_cast<float>(source_->width());
  const float ih = static_cast<float>(source_->height());
  if (display_size.x <= 0.0F) display_size.x = iw;
  if (display_size.y <= 0.0F) display_size.y = ih;
  ImGui::Image(static_cast<ImTextureID>(static_cast<std::uintptr_t>(tex_)),
               display_size);
}

ImVec2 ImageView::image_size() const {
  if (!source_) return ImVec2(0, 0);
  return ImVec2(static_cast<float>(source_->width()),
                static_cast<float>(source_->height()));
}

}  // namespace framework2d
