#pragma once

#include <glm/glm.hpp>

#include <string>

struct GLFWwindow;

namespace framework3d {

// GLFW + OpenGL 3.3 Core + Dear ImGui shell with depth buffer.
// Subclass or compose: override on_update, on_render, on_gui.
class App {
 public:
  App(std::string title, int width = 1280, int height = 720);
  virtual ~App();

  App(const App&) = delete;
  App& operator=(const App&) = delete;

  int run();

  int framebuffer_width() const { return fb_width_; }
  int framebuffer_height() const { return fb_height_; }
  float delta_seconds() const { return static_cast<float>(delta_sec_); }

 protected:
  virtual void on_update(double /*dt_sec*/) {}
  virtual void on_render() {}
  virtual void on_gui() {}

  // RGBA clear color (components x,y,z,w) used before each frame's on_render.
  virtual glm::vec4 background_color() const {
    return glm::vec4(0.08F, 0.08F, 0.10F, 1.0F);
  }

  GLFWwindow* window() const { return window_; }

 private:
  void shutdown_imgui();
  void poll_one_frame();
  void new_imgui_frame();
  void render_imgui();
  void refresh_framebuffer_size();
  static void framebuffer_size_cb(GLFWwindow* win, int w, int h);

  std::string title_;
  int width_ = 0;
  int height_ = 0;
  int fb_width_ = 0;
  int fb_height_ = 0;
  GLFWwindow* window_ = nullptr;
  double last_time_ = 0.0;
  double delta_sec_ = 0.0;
};

}  // namespace framework3d
