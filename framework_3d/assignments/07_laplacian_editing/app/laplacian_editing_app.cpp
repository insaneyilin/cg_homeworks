#include "laplacian_editing_app.hpp"

#include "../core/mesh_io.hpp"
#include "../core/normal_util.hpp"
#include "../core/picking.hpp"
#include "../core/selection.hpp"
#include "../core/topology.hpp"
#include "gl_headers.hpp"

#include <imgui.h>

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

namespace lapedit07 {
namespace {

const char* kMeshVertexGlsl = R"(
#version 150
uniform mat4 u_model;
uniform mat4 u_view;
uniform mat4 u_proj;
in vec3 a_pos;
in vec3 a_nrm;
out vec3 v_world_nrm;
void main() {
  v_world_nrm = mat3(u_model) * a_nrm;
  gl_Position = u_proj * u_view * u_model * vec4(a_pos, 1.0);
}
)";

const char* kMeshFragmentGlsl = R"(
#version 150
in vec3 v_world_nrm;
uniform vec3 u_light_dir;
uniform vec3 u_mesh_color;
out vec4 frag_color;
void main() {
  vec3 n = normalize(v_world_nrm);
  vec3 l = normalize(-u_light_dir);
  float ndl = abs(dot(n, l));
  float amb = 0.2;
  vec3 c = u_mesh_color * (amb + (1.0 - amb) * ndl);
  frag_color = vec4(c, 1.0);
}
)";

const char* kPointVertexGlsl = R"(
#version 150
uniform mat4 u_model;
uniform mat4 u_view;
uniform mat4 u_proj;
uniform float u_point_size;
in vec3 a_pos;
void main() {
  gl_Position = u_proj * u_view * u_model * vec4(a_pos, 1.0);
  gl_PointSize = u_point_size;
}
)";

const char* kPointFragmentGlsl = R"(
#version 150
uniform vec3 u_color;
out vec4 frag_color;
void main() {
  frag_color = vec4(u_color, 1.0);
}
)";

constexpr char kDefaultMeshPath[] = "homeworks/07_laplacian_editing/data/bunny.obj";

const char* WeightName(LaplacianWeightMode mode) {
  return mode == LaplacianWeightMode::kCotangent ? "cotangent" : "uniform";
}

glm::vec3 ComputeMeshCenter(const TriangleMesh& mesh) {
  if (mesh.positions.empty()) {
    return glm::vec3(0.0F);
  }
  glm::vec3 min_p = mesh.positions[0];
  glm::vec3 max_p = mesh.positions[0];
  for (const glm::vec3& p : mesh.positions) {
    min_p = glm::min(min_p, p);
    max_p = glm::max(max_p, p);
  }
  return 0.5F * (min_p + max_p);
}

glm::vec3 MapToArcball(const glm::vec2& mouse_fb, int fb_width, int fb_height) {
  const float w = static_cast<float>(std::max(1, fb_width));
  const float h = static_cast<float>(std::max(1, fb_height));
  float x = (2.0F * mouse_fb.x - w) / w;
  float y = (h - 2.0F * mouse_fb.y) / h;
  const float len2 = x * x + y * y;
  float z = 0.0F;
  if (len2 <= 1.0F) {
    z = std::sqrt(std::max(0.0F, 1.0F - len2));
  } else {
    const float inv_len = 1.0F / std::sqrt(len2);
    x *= inv_len;
    y *= inv_len;
  }
  return glm::vec3(x, y, z);
}

bool IsCtrlOnlyDown(GLFWwindow* window) {
  if (window == nullptr) {
    return false;
  }
  const bool ctrl_down = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
                         glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
  const bool cmd_down = glfwGetKey(window, GLFW_KEY_LEFT_SUPER) == GLFW_PRESS ||
                        glfwGetKey(window, GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS;
  return ctrl_down && !cmd_down;
}

}  // namespace

LaplacianEditingApp::LaplacianEditingApp()
    : framework3d::App("Homework 07 - Laplacian Mesh Editing", 1360, 840),
      mesh_prog_(kMeshVertexGlsl, kMeshFragmentGlsl),
      point_prog_(kPointVertexGlsl, kPointFragmentGlsl) {
  solve_options_.weight_mode = LaplacianWeightMode::kCotangent;
  solve_options_.use_rotation_invariant = true;
  solve_options_.max_iterations = 15;
  solve_options_.tolerance = 1.0e-5F;
  solve_options_.constraint_weight = 2000.0F;

  std::snprintf(mesh_path_buffer_, sizeof(mesh_path_buffer_), "%s", kDefaultMeshPath);
  mesh_path_ = kDefaultMeshPath;
  if (!LoadDefaultMesh()) {
    status_text_ = "Failed to load default mesh from homework data.";
  }
  glEnable(GL_PROGRAM_POINT_SIZE);
}

LaplacianEditingApp::~LaplacianEditingApp() { ReleaseGlObjects(); }

void LaplacianEditingApp::on_update(double /*dt_sec*/) {
  const float w = static_cast<float>(std::max(1, framebuffer_width()));
  const float h = static_cast<float>(std::max(1, framebuffer_height()));
  cam_.set_aspect(w / h);
  cam_.set_focal(orbit_center_);
}

glm::vec4 LaplacianEditingApp::background_color() const { return clear_color_; }

void LaplacianEditingApp::on_gui() {
  HandleMouseInteractions();

  ImGui::Begin("Laplacian Editing");
  ImGui::InputText("OBJ path", mesh_path_buffer_, sizeof(mesh_path_buffer_));
  if (ImGui::Button("Load Mesh")) {
    LoadMeshFromPath(std::string(mesh_path_buffer_));
  }
  ImGui::SameLine();
  if (ImGui::Button("Reset Mesh+Selection")) {
    ResetMeshAndSelection();
  }
  ImGui::Separator();

  int mode_idx = static_cast<int>(mode_);
  ImGui::RadioButton("SelectFixed", &mode_idx, static_cast<int>(EditMode::kSelectFixed));
  ImGui::SameLine();
  ImGui::RadioButton("SelectHandles", &mode_idx, static_cast<int>(EditMode::kSelectHandles));
  ImGui::SameLine();
  ImGui::RadioButton("DragHandles", &mode_idx, static_cast<int>(EditMode::kDragHandles));
  mode_ = static_cast<EditMode>(mode_idx);

  int weight_idx = (solve_options_.weight_mode == LaplacianWeightMode::kCotangent) ? 1 : 0;
  ImGui::RadioButton("Uniform", &weight_idx, 0);
  ImGui::SameLine();
  ImGui::RadioButton("Cotangent", &weight_idx, 1);
  solve_options_.weight_mode =
      (weight_idx == 1) ? LaplacianWeightMode::kCotangent : LaplacianWeightMode::kUniform;

  ImGui::Checkbox("Rotation-invariant refinement", &solve_options_.use_rotation_invariant);
  ImGui::SliderInt("Max iterations", &solve_options_.max_iterations, 1, 80);
  ImGui::SliderFloat("Tolerance", &solve_options_.tolerance, 1.0e-8F, 1.0e-3F, "%.1e",
                     ImGuiSliderFlags_Logarithmic);
  ImGui::SliderFloat("Constraint weight", &solve_options_.constraint_weight, 10.0F, 20000.0F,
                     "%.1f", ImGuiSliderFlags_Logarithmic);

  if (ImGui::Button("Solve Once")) {
    SolveCurrentEdit();
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear Selection")) {
    ClearSelection(&selection_);
    handle_targets_.clear();
    UploadSelectionPoints();
  }

  ImGui::Separator();
  ImGui::Text("Vertices: %d", static_cast<int>(rest_mesh_.vertex_count()));
  ImGui::Text("Faces: %d", static_cast<int>(rest_mesh_.face_count()));
  ImGui::Text("Fixed: %d", static_cast<int>(selection_.fixed_vertices.size()));
  ImGui::Text("Handles: %d", static_cast<int>(selection_.handle_vertices.size()));
  ImGui::Text("Weight mode: %s", WeightName(solve_options_.weight_mode));
  ImGui::Text("Iterations: %d", solve_stats_.iterations);
  ImGui::Text("Elapsed: %.3f ms", solve_stats_.elapsed_ms);
  ImGui::Text("Converged: %s", solve_stats_.converged ? "yes" : "no");
  ImGui::Text("Max displacement: %.6e", solve_stats_.max_displacement);
  ImGui::TextWrapped("Note: %s", solve_stats_.note.c_str());
  ImGui::TextWrapped("Status: %s", status_text_.c_str());
  const bool ctrl_down_ui = window() != nullptr &&
                            (glfwGetKey(window(), GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
                             glfwGetKey(window(), GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS);
  const bool cmd_down_ui =
      window() != nullptr &&
      (glfwGetKey(window(), GLFW_KEY_LEFT_SUPER) == GLFW_PRESS ||
       glfwGetKey(window(), GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS);
  const bool orbit_modifier_ui = ctrl_down_ui && !cmd_down_ui;
  ImGui::Text("CtrlDown: %s | CmdDown: %s | OrbitModifier: %s",
              ctrl_down_ui ? "true" : "false", cmd_down_ui ? "true" : "false",
              orbit_modifier_ui ? "true" : "false");
  ImGui::ColorEdit3("Clear color", &clear_color_.x);
  ImGui::ColorEdit3("Mesh color", &mesh_color_.x);
  ImGui::SliderFloat3("Light direction", &light_dir_.x, -1.0F, 1.0F);
  ImGui::Text("Ctrl+(LMB/RMB): rotate around fixed model center. Wheel: zoom. LMB: select/drag.");
  ImGui::End();
}

void LaplacianEditingApp::HandleMouseInteractions() {
  ImGuiIO& io = ImGui::GetIO();
  const bool orbit_modifier = IsCtrlOnlyDown(window());
  const bool scene_can_capture_mouse = !io.WantCaptureMouse;
  const bool left_down = ImGui::IsMouseDown(ImGuiMouseButton_Left);
  const bool right_down = ImGui::IsMouseDown(ImGuiMouseButton_Right);
  const bool orbit_drag_down = left_down || right_down;
  const bool left_clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
  const bool left_released = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
  const glm::vec2 mouse_fb = ToFramebufferMousePos(glm::vec2(io.MousePos.x, io.MousePos.y));

  if (scene_can_capture_mouse && orbit_modifier && orbit_drag_down) {
    if (std::abs(io.MouseDelta.x) > 0.0F || std::abs(io.MouseDelta.y) > 0.0F) {
      constexpr float kSens = 0.006F;
      cam_.orbit(io.MouseDelta.x * kSens, -io.MouseDelta.y * kSens);
    }
    active_drag_vertex_ = -1;
    hover_vertex_ = -1;
    UploadSelectionPoints();
    return;
  }

  if (scene_can_capture_mouse) {
    if (io.MouseWheel != 0.0F) {
      cam_.add_distance(-io.MouseWheel * 0.45F);
    }
  }

  if (!scene_can_capture_mouse || rest_mesh_.empty()) {
    active_drag_vertex_ = -1;
    hover_vertex_ = -1;
    UploadSelectionPoints();
    return;
  }
  const PickResult hover_pick =
      PickVertexScreenSpace(deformed_mesh_, cam_.view(), cam_.projection(), framebuffer_width(),
                            framebuffer_height(), mouse_fb, 18.0F);
  const int prev_hover = hover_vertex_;
  hover_vertex_ = hover_pick.vertex_index;
  if (prev_hover != hover_vertex_) {
    UploadSelectionPoints();
  }

  if (mode_ == EditMode::kSelectFixed && left_clicked) {
    const PickResult pick =
        PickVertexScreenSpace(deformed_mesh_, cam_.view(), cam_.projection(), framebuffer_width(),
                              framebuffer_height(), mouse_fb, 18.0F);
    if (pick.vertex_index >= 0) {
      ToggleFixedVertex(pick.vertex_index, &selection_);
      handle_targets_.erase(pick.vertex_index);
      UploadSelectionPoints();
      status_text_ = "Updated fixed selection.";
    }
  } else if (mode_ == EditMode::kSelectHandles && left_clicked) {
    const PickResult pick =
        PickVertexScreenSpace(deformed_mesh_, cam_.view(), cam_.projection(), framebuffer_width(),
                              framebuffer_height(), mouse_fb, 18.0F);
    if (pick.vertex_index >= 0) {
      const bool inserted = ToggleHandleVertex(pick.vertex_index, &selection_);
      if (inserted) {
        handle_targets_[pick.vertex_index] = deformed_mesh_.positions[pick.vertex_index];
      } else {
        handle_targets_.erase(pick.vertex_index);
      }
      UploadSelectionPoints();
      status_text_ = "Updated handle selection.";
    }
  } else if (mode_ == EditMode::kDragHandles) {
    if (left_clicked) {
      BeginHandleDrag(mouse_fb);
    }
    if (left_down && active_drag_vertex_ >= 0) {
      if (UpdateHandleDrag(mouse_fb)) {
        SolveCurrentEdit();
      }
    }
    if (left_released) {
      active_drag_vertex_ = -1;
    }
  }
}

bool LaplacianEditingApp::BeginHandleDrag(const glm::vec2& mouse_pos) {
  const PickResult pick =
      PickVertexScreenSpace(deformed_mesh_, cam_.view(), cam_.projection(), framebuffer_width(),
                            framebuffer_height(), mouse_pos, 16.0F);
  if (pick.vertex_index < 0 || selection_.handle_vertices.count(pick.vertex_index) == 0U) {
    active_drag_vertex_ = -1;
    return false;
  }
  active_drag_vertex_ = pick.vertex_index;
  active_drag_depth_ = pick.depth01;
  return true;
}

bool LaplacianEditingApp::UpdateHandleDrag(const glm::vec2& mouse_pos) {
  if (active_drag_vertex_ < 0) {
    return false;
  }
  const glm::vec3 target = UnprojectWithDepth(mouse_pos, active_drag_depth_);
  if (!std::isfinite(target.x) || !std::isfinite(target.y) || !std::isfinite(target.z)) {
    return false;
  }
  handle_targets_[active_drag_vertex_] = target;
  return true;
}

glm::vec3 LaplacianEditingApp::UnprojectWithDepth(const glm::vec2& mouse_pos, float depth01) const {
  const glm::vec4 viewport(0.0F, 0.0F, static_cast<float>(framebuffer_width()),
                           static_cast<float>(framebuffer_height()));
  const glm::vec3 win(mouse_pos.x, static_cast<float>(framebuffer_height()) - mouse_pos.y, depth01);
  return glm::unProject(win, cam_.view(), cam_.projection(), viewport);
}

glm::vec2 LaplacianEditingApp::ToFramebufferMousePos(const glm::vec2& imgui_mouse_pos) const {
  const ImGuiIO& io = ImGui::GetIO();
  const float sx = (io.DisplaySize.x > 1.0F) ? (static_cast<float>(framebuffer_width()) / io.DisplaySize.x)
                                             : 1.0F;
  const float sy = (io.DisplaySize.y > 1.0F)
                       ? (static_cast<float>(framebuffer_height()) / io.DisplaySize.y)
                       : 1.0F;
  return glm::vec2(imgui_mouse_pos.x * sx, imgui_mouse_pos.y * sy);
}

void LaplacianEditingApp::on_render() {
  if (mesh_vao_ == 0 || mesh_index_count_ == 0) {
    return;
  }
  glm::vec3 light = light_dir_;
  const float len = glm::length(light);
  if (len > 1.0e-4F) {
    light /= len;
  } else {
    light = glm::vec3(0.35F, 0.85F, 0.4F);
  }
  mesh_prog_.use();
  mesh_prog_.set_mat4("u_model", glm::mat4(1.0F));
  mesh_prog_.set_mat4("u_view", cam_.view());
  mesh_prog_.set_mat4("u_proj", cam_.projection());
  mesh_prog_.set_vec3("u_light_dir", light);
  mesh_prog_.set_vec3("u_mesh_color", mesh_color_);
  glDisable(GL_CULL_FACE);
  glBindVertexArray(mesh_vao_);
  glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh_index_count_), GL_UNSIGNED_INT, nullptr);
  glBindVertexArray(0);
  glEnable(GL_CULL_FACE);

  point_prog_.use();
  point_prog_.set_mat4("u_model", glm::mat4(1.0F));
  point_prog_.set_mat4("u_view", cam_.view());
  point_prog_.set_mat4("u_proj", cam_.projection());

  glDisable(GL_DEPTH_TEST);
  if (fixed_vao_ != 0 && fixed_count_ > 0) {
    point_prog_.set_vec3("u_color", glm::vec3(0.20F, 0.85F, 0.30F));
    point_prog_.set_float("u_point_size", 16.0F);
    glBindVertexArray(fixed_vao_);
    glDrawArrays(GL_POINTS, 0, fixed_count_);
  }
  if (handle_vao_ != 0 && handle_count_ > 0) {
    point_prog_.set_vec3("u_color", glm::vec3(1.0F, 0.35F, 0.30F));
    point_prog_.set_float("u_point_size", 20.0F);
    glBindVertexArray(handle_vao_);
    glDrawArrays(GL_POINTS, 0, handle_count_);
  }
  if (hover_vao_ != 0 && hover_count_ > 0) {
    point_prog_.set_vec3("u_color", glm::vec3(1.0F, 0.95F, 0.20F));
    point_prog_.set_float("u_point_size", 24.0F);
    glBindVertexArray(hover_vao_);
    glDrawArrays(GL_POINTS, 0, hover_count_);
  }
  glBindVertexArray(0);
  glEnable(GL_DEPTH_TEST);
}

bool LaplacianEditingApp::LoadMeshFromPath(const std::string& path) {
  TriangleMesh mesh;
  std::string error;
  if (!LoadObjMesh(path, &mesh, &error)) {
    status_text_ = error;
    return false;
  }
  CenterAndScaleToUnit(&mesh);
  MeshTopology topo;
  if (!BuildTopology(mesh, &topo, &error)) {
    status_text_ = error;
    return false;
  }
  rest_mesh_ = std::move(mesh);
  deformed_mesh_ = rest_mesh_;
  topo_ = std::move(topo);
  orbit_center_ = ComputeMeshCenter(rest_mesh_);
  mesh_path_ = path;
  ClearSelection(&selection_);
  handle_targets_.clear();
  solve_stats_ = SolveStats{};
  UploadMeshGeometry();
  UploadSelectionPoints();
  FocusCameraOnMesh(deformed_mesh_);
  status_text_ = "Mesh loaded.";
  return true;
}

bool LaplacianEditingApp::LoadDefaultMesh() {
  const std::array<std::string, 4> prefixes = {"", "../", "../../", "../../../"};
  for (const std::string& pref : prefixes) {
    const std::string path = pref + std::string(kDefaultMeshPath);
    if (!std::filesystem::exists(path)) {
      continue;
    }
    std::snprintf(mesh_path_buffer_, sizeof(mesh_path_buffer_), "%s", path.c_str());
    if (LoadMeshFromPath(path)) {
      return true;
    }
  }
  return false;
}

void LaplacianEditingApp::ResetMeshAndSelection() {
  deformed_mesh_ = rest_mesh_;
  ClearSelection(&selection_);
  handle_targets_.clear();
  solve_stats_ = SolveStats{};
  UploadMeshGeometry();
  UploadSelectionPoints();
  FocusCameraOnMesh(deformed_mesh_);
  status_text_ = "Reset to original mesh.";
}

bool LaplacianEditingApp::SolveCurrentEdit() {
  if (rest_mesh_.empty()) {
    status_text_ = "No mesh loaded.";
    return false;
  }
  TriangleMesh solved;
  SolveStats stats;
  std::string error;
  if (!SolveLaplacianEditing(rest_mesh_, topo_, selection_, handle_targets_, solve_options_, &solved,
                             &stats, &error)) {
    status_text_ = error;
    return false;
  }
  deformed_mesh_ = std::move(solved);
  solve_stats_ = stats;
  UploadMeshGeometry();
  UploadSelectionPoints();
  status_text_ = "Solve succeeded.";
  return true;
}

void LaplacianEditingApp::UploadMeshGeometry() {
  const std::vector<float> data = BuildInterleavedPosNormal(deformed_mesh_);
  if (mesh_ebo_ != 0) {
    glDeleteBuffers(1, &mesh_ebo_);
    mesh_ebo_ = 0;
  }
  if (mesh_vbo_ != 0) {
    glDeleteBuffers(1, &mesh_vbo_);
    mesh_vbo_ = 0;
  }
  if (mesh_vao_ != 0) {
    glDeleteVertexArrays(1, &mesh_vao_);
    mesh_vao_ = 0;
  }
  mesh_index_count_ = deformed_mesh_.indices.size();
  glGenVertexArrays(1, &mesh_vao_);
  glGenBuffers(1, &mesh_vbo_);
  glGenBuffers(1, &mesh_ebo_);
  glBindVertexArray(mesh_vao_);
  glBindBuffer(GL_ARRAY_BUFFER, mesh_vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<ptrdiff_t>(data.size() * sizeof(float)), data.data(),
               GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh_ebo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<ptrdiff_t>(deformed_mesh_.indices.size() * sizeof(unsigned int)),
               deformed_mesh_.indices.data(), GL_STATIC_DRAW);
  constexpr int stride = 6 * static_cast<int>(sizeof(float));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(3 * sizeof(float)));
  glBindVertexArray(0);
}

void LaplacianEditingApp::UploadSelectionPoints() {
  std::vector<glm::vec3> fixed_points;
  fixed_points.reserve(selection_.fixed_vertices.size());
  for (int v : selection_.fixed_vertices) {
    if (v < 0 || static_cast<std::size_t>(v) >= deformed_mesh_.positions.size()) {
      continue;
    }
    fixed_points.push_back(deformed_mesh_.positions[static_cast<std::size_t>(v)]);
  }

  std::vector<glm::vec3> handle_points;
  handle_points.reserve(selection_.handle_vertices.size());
  for (int v : selection_.handle_vertices) {
    const auto it = handle_targets_.find(v);
    if (it != handle_targets_.end()) {
      handle_points.push_back(it->second);
    } else if (v >= 0 && static_cast<std::size_t>(v) < deformed_mesh_.positions.size()) {
      handle_points.push_back(deformed_mesh_.positions[static_cast<std::size_t>(v)]);
    }
  }

  if (fixed_vbo_ != 0) {
    glDeleteBuffers(1, &fixed_vbo_);
    fixed_vbo_ = 0;
  }
  if (fixed_vao_ != 0) {
    glDeleteVertexArrays(1, &fixed_vao_);
    fixed_vao_ = 0;
  }
  if (handle_vbo_ != 0) {
    glDeleteBuffers(1, &handle_vbo_);
    handle_vbo_ = 0;
  }
  if (handle_vao_ != 0) {
    glDeleteVertexArrays(1, &handle_vao_);
    handle_vao_ = 0;
  }
  if (hover_vbo_ != 0) {
    glDeleteBuffers(1, &hover_vbo_);
    hover_vbo_ = 0;
  }
  if (hover_vao_ != 0) {
    glDeleteVertexArrays(1, &hover_vao_);
    hover_vao_ = 0;
  }

  fixed_count_ = static_cast<int>(fixed_points.size());
  if (fixed_count_ > 0) {
    glGenVertexArrays(1, &fixed_vao_);
    glGenBuffers(1, &fixed_vbo_);
    glBindVertexArray(fixed_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, fixed_vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<ptrdiff_t>(fixed_points.size() * sizeof(glm::vec3)),
                 fixed_points.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<int>(sizeof(glm::vec3)), nullptr);
  }

  handle_count_ = static_cast<int>(handle_points.size());
  if (handle_count_ > 0) {
    glGenVertexArrays(1, &handle_vao_);
    glGenBuffers(1, &handle_vbo_);
    glBindVertexArray(handle_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, handle_vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<ptrdiff_t>(handle_points.size() * sizeof(glm::vec3)),
                 handle_points.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<int>(sizeof(glm::vec3)), nullptr);
  }
  hover_count_ = 0;
  if (hover_vertex_ >= 0 && static_cast<std::size_t>(hover_vertex_) < deformed_mesh_.positions.size()) {
    const glm::vec3 hover_p = deformed_mesh_.positions[static_cast<std::size_t>(hover_vertex_)];
    glGenVertexArrays(1, &hover_vao_);
    glGenBuffers(1, &hover_vbo_);
    glBindVertexArray(hover_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, hover_vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<ptrdiff_t>(sizeof(glm::vec3)), &hover_p,
                 GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<int>(sizeof(glm::vec3)), nullptr);
    hover_count_ = 1;
  }
  glBindVertexArray(0);
}

void LaplacianEditingApp::ReleaseGlObjects() {
  if (mesh_ebo_ != 0) {
    glDeleteBuffers(1, &mesh_ebo_);
    mesh_ebo_ = 0;
  }
  if (mesh_vbo_ != 0) {
    glDeleteBuffers(1, &mesh_vbo_);
    mesh_vbo_ = 0;
  }
  if (mesh_vao_ != 0) {
    glDeleteVertexArrays(1, &mesh_vao_);
    mesh_vao_ = 0;
  }
  if (fixed_vbo_ != 0) {
    glDeleteBuffers(1, &fixed_vbo_);
    fixed_vbo_ = 0;
  }
  if (fixed_vao_ != 0) {
    glDeleteVertexArrays(1, &fixed_vao_);
    fixed_vao_ = 0;
  }
  if (handle_vbo_ != 0) {
    glDeleteBuffers(1, &handle_vbo_);
    handle_vbo_ = 0;
  }
  if (handle_vao_ != 0) {
    glDeleteVertexArrays(1, &handle_vao_);
    handle_vao_ = 0;
  }
  if (hover_vbo_ != 0) {
    glDeleteBuffers(1, &hover_vbo_);
    hover_vbo_ = 0;
  }
  if (hover_vao_ != 0) {
    glDeleteVertexArrays(1, &hover_vao_);
    hover_vao_ = 0;
  }
}

void LaplacianEditingApp::CenterAndScaleToUnit(TriangleMesh* mesh) {
  if (mesh == nullptr || mesh->positions.empty()) {
    return;
  }
  glm::vec3 min_p = mesh->positions[0];
  glm::vec3 max_p = mesh->positions[0];
  for (const glm::vec3& p : mesh->positions) {
    min_p = glm::min(min_p, p);
    max_p = glm::max(max_p, p);
  }
  const glm::vec3 center = 0.5F * (min_p + max_p);
  const glm::vec3 ext = max_p - min_p;
  const float scale = 1.0F / std::max({ext.x, ext.y, ext.z, 1.0e-6F});
  for (glm::vec3& p : mesh->positions) {
    p = (p - center) * scale;
  }
}

void LaplacianEditingApp::FocusCameraOnMesh(const TriangleMesh& mesh) {
  if (mesh.positions.empty()) {
    return;
  }
  for (const glm::vec3& p : mesh.positions) {
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
      return;
    }
  }
  glm::vec3 min_p = mesh.positions[0];
  glm::vec3 max_p = mesh.positions[0];
  for (const glm::vec3& p : mesh.positions) {
    min_p = glm::min(min_p, p);
    max_p = glm::max(max_p, p);
  }
  const glm::vec3 center = 0.5F * (min_p + max_p);
  const glm::vec3 ext = max_p - min_p;
  const float radius = 0.5F * std::max({ext.x, ext.y, ext.z, 1.0e-4F});
  cam_.set_focal(center);
  cam_.set_distance(std::max(0.4F, radius * 3.0F));
}

}  // namespace lapedit07
