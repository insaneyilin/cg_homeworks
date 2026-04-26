#pragma once

#include <string>

struct GLFWwindow;

namespace framework2d {

// GLFW + Dear ImGui application shell. Subclass and override frame().
class App {
 public:
  App(std::string title, int width = 1280, int height = 720);
  virtual ~App();

  App(const App&) = delete;
  App& operator=(const App&) = delete;

  int run();

 protected:
  virtual void frame() {}

  GLFWwindow* window() const { return window_; }

 private:
  void shutdown_imgui();
  void poll_one_frame();

  std::string title_;
  int width_;
  int height_;
  GLFWwindow* window_ = nullptr;
};

}  // namespace framework2d
