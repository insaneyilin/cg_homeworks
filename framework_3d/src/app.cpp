#include "app.hpp"

#include "gl_headers.hpp"

#include <glm/glm.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cstdio>
#include <stdexcept>

namespace framework3d {
namespace {

void glfw_error_cb(int code, const char* desc) {
  std::fprintf(stderr, "GLFW error %d: %s\n", code, desc);
}

const char* glsl_version() {
#if defined(__APPLE__)
  return "#version 150";
#else
  return "#version 330";
#endif
}

}  // namespace

void App::framebuffer_size_cb(GLFWwindow* win, int w, int h) {
  auto* self = static_cast<App*>(glfwGetWindowUserPointer(win));
  if (self != nullptr) {
    self->fb_width_ = w;
    self->fb_height_ = h;
  }
}

App::App(std::string title, int width, int height)
    : title_(std::move(title)), width_(width), height_(height) {
  glfwSetErrorCallback(glfw_error_cb);
  if (!glfwInit()) {
    throw std::runtime_error("glfwInit failed");
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

  window_ = glfwCreateWindow(width_, height_, title_.c_str(), nullptr, nullptr);
  if (!window_) {
    glfwTerminate();
    throw std::runtime_error("glfwCreateWindow failed");
  }

  glfwMakeContextCurrent(window_);
  glfwSwapInterval(1);
  glfwSetWindowUserPointer(window_, this);
  glfwSetFramebufferSizeCallback(window_, framebuffer_size_cb);
  refresh_framebuffer_size();

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

  float x_scale = 1.0F;
  float y_scale = 1.0F;
  glfwGetWindowContentScale(window_, &x_scale, &y_scale);
  io.FontGlobalScale = x_scale;

  ImGui::StyleColorsDark();
  if (!ImGui_ImplGlfw_InitForOpenGL(window_, true)) {
    ImGui::DestroyContext();
    glfwDestroyWindow(window_);
    window_ = nullptr;
    glfwTerminate();
    throw std::runtime_error("ImGui_ImplGlfw_InitForOpenGL failed");
  }
  if (!ImGui_ImplOpenGL3_Init(glsl_version())) {
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window_);
    window_ = nullptr;
    glfwTerminate();
    throw std::runtime_error("ImGui_ImplOpenGL3_Init failed");
  }

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);

  last_time_ = glfwGetTime();
}

App::~App() {
  shutdown_imgui();
  if (window_) {
    glfwDestroyWindow(window_);
    window_ = nullptr;
  }
  glfwTerminate();
}

void App::shutdown_imgui() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}

void App::refresh_framebuffer_size() {
  glfwGetFramebufferSize(window_, &fb_width_, &fb_height_);
  if (fb_width_ <= 0) {
    fb_width_ = width_;
  }
  if (fb_height_ <= 0) {
    fb_height_ = height_;
  }
}

void App::poll_one_frame() { glfwPollEvents(); }

void App::new_imgui_frame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
}

void App::render_imgui() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

int App::run() {
  while (!glfwWindowShouldClose(window_)) {
    poll_one_frame();

    const double now = glfwGetTime();
    delta_sec_ = now - last_time_;
    last_time_ = now;
    on_update(delta_sec_);

    new_imgui_frame();
    on_gui();

    refresh_framebuffer_size();
    glViewport(0, 0, fb_width_, fb_height_);
    const glm::vec4 bg = background_color();
    glClearColor(bg.x, bg.y, bg.z, bg.w);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    on_render();

    render_imgui();
    glfwSwapBuffers(window_);
  }
  return 0;
}

}  // namespace framework3d
