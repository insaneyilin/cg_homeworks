#include "minimal_surface_app.hpp"

#include "../core/mesh_io.hpp"
#include "../core/minimal_surface_solver.hpp"
#include "../core/normal_util.hpp"
#include "../core/topology.hpp"
#include "gl_headers.hpp"

#include <imgui.h>

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

namespace minimal05 {
namespace {

const char* kVertexGlsl = R"(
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

const char* kFragmentGlsl = R"(
#version 150
in vec3 v_world_nrm;
uniform vec3 u_light_dir;
uniform vec3 u_base_color;
out vec4 frag_color;
void main() {
  vec3 n = normalize(v_world_nrm);
  vec3 L = normalize(-u_light_dir);
  // Two-sided lighting so back faces are still visible while orbiting.
  float ndl = abs(dot(n, L));
  float amb = 0.2;
  vec3 c = u_base_color * (amb + (1.0 - amb) * ndl);
  frag_color = vec4(c, 1.0);
}
)";

constexpr char kDefaultPath[] = "homeworks/05_minimal_surfaces/obj_data/Bunny_head.obj";

}  // namespace

MinimalSurfaceApp::MinimalSurfaceApp()
    : framework3d::App("Homework 05 - Minimal Surface", 1360, 840),
      prog_(kVertexGlsl, kFragmentGlsl) {
  options_.max_iterations = 300;
  options_.tolerance = 1.0e-5F;
  std::snprintf(path_buffer_, sizeof(path_buffer_), "%s", kDefaultPath);
  mesh_path_ = kDefaultPath;
  if (!LoadDefaultMesh()) {
    status_text_ =
        "Failed to load default mesh. Please input a valid OBJ path and click Load.";
  } else {
    SolveCurrentMethod();
  }
}

void MinimalSurfaceApp::on_update(double /*dt_sec*/) {
  const float w = static_cast<float>(std::max(1, framebuffer_width()));
  const float h = static_cast<float>(std::max(1, framebuffer_height()));
  cam_.set_aspect(w / h);
}

glm::vec4 MinimalSurfaceApp::background_color() const { return clear_color_; }

void MinimalSurfaceApp::on_gui() {
  ImGuiIO& io = ImGui::GetIO();
  if (!io.WantCaptureMouse) {
    if (io.MouseWheel != 0.0F) {
      cam_.add_distance(-io.MouseWheel * 0.45F);
    }
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
      constexpr float kSens = 0.005F;
      cam_.orbit(io.MouseDelta.x * kSens, -io.MouseDelta.y * kSens);
    }
    if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
      const float pan_scale = cam_.distance() * 0.0015F;
      cam_.pan(-io.MouseDelta.x * pan_scale, io.MouseDelta.y * pan_scale);
    }
  }

  ImGui::Begin("Minimal Surface");
  ImGui::InputText("OBJ path", path_buffer_, sizeof(path_buffer_));
  if (ImGui::Button("Load")) {
    LoadMeshFromPath(std::string(path_buffer_));
  }
  ImGui::SameLine();
  if (ImGui::Button("Reset to Input")) {
    ResetToInput();
  }

  const int method_idx = (method_ == SolveMethod::kLocalIterative) ? 0 : 1;
  int new_method = method_idx;
  ImGui::RadioButton("Local iterative", &new_method, 0);
  ImGui::SameLine();
  ImGui::RadioButton("Global harmonic", &new_method, 1);
  method_ = (new_method == 0) ? SolveMethod::kLocalIterative : SolveMethod::kGlobalHarmonic;

  ImGui::SliderInt("Max iterations", &options_.max_iterations, 10, 2000);
  ImGui::SliderFloat("Tolerance", &options_.tolerance, 1.0e-7F, 1.0e-3F, "%.1e",
                     ImGuiSliderFlags_Logarithmic);

  if (ImGui::Button("Solve")) {
    SolveCurrentMethod();
  }

  ImGui::Separator();
  ImGui::Text("Vertices: %d", static_cast<int>(input_mesh_.vertex_count()));
  ImGui::Text("Faces: %d", static_cast<int>(input_mesh_.face_count()));
  ImGui::Text("Boundary vertices: %d", static_cast<int>(topo_.boundary_vertices.size()));
  ImGui::Text("Interior vertices: %d", static_cast<int>(topo_.interior_vertices.size()));
  ImGui::Text("Elapsed: %.3f ms", stats_.elapsed_ms);
  ImGui::Text("Iterations: %d", stats_.iterations);
  ImGui::Text("Max displacement: %.6e", stats_.max_displacement);
  ImGui::Text("Converged: %s", stats_.converged ? "yes" : "no");
  ImGui::TextWrapped("Note: %s", stats_.note.c_str());
  ImGui::TextWrapped("Status: %s", status_text_.c_str());

  ImGui::ColorEdit3("Clear color", &clear_color_.x);
  ImGui::ColorEdit3("Surface color", &base_color_.x);
  ImGui::SliderFloat3("Light direction", &light_dir_.x, -1.0F, 1.0F);
  ImGui::Text("LMB drag: orbit. RMB drag: pan. Mouse wheel: zoom.");
  ImGui::End();
}

void MinimalSurfaceApp::on_render() {
  glm::vec3 light = light_dir_;
  const float len = glm::length(light);
  if (len > 1.0e-4F) {
    light /= len;
  } else {
    light = glm::vec3(0.35F, 0.85F, 0.4F);
  }

  prog_.use();
  prog_.set_mat4("u_model", glm::mat4(1.0F));
  prog_.set_mat4("u_view", cam_.view());
  prog_.set_mat4("u_proj", cam_.projection());
  prog_.set_vec3("u_light_dir", light);
  prog_.set_vec3("u_base_color", base_color_);
  glDisable(GL_CULL_FACE);
  render_mesh_.draw();
  glEnable(GL_CULL_FACE);
}

bool MinimalSurfaceApp::LoadMeshFromPath(const std::string& path) {
  TriangleMesh mesh;
  std::string error;
  if (!LoadObjMesh(path, &mesh, &error)) {
    status_text_ = error;
    return false;
  }
  CenterAndScaleToUnit(&mesh);

  MeshTopology topo;
  if (!BuildTopology(mesh, &topo)) {
    status_text_ = "Failed to build topology.";
    return false;
  }

  input_mesh_ = std::move(mesh);
  solved_mesh_ = input_mesh_;
  topo_ = std::move(topo);
  mesh_path_ = path;
  status_text_ = "Mesh loaded.";
  FocusCameraOnMesh(solved_mesh_);
  UploadRenderMesh();
  return true;
}

bool MinimalSurfaceApp::LoadDefaultMesh() {
  std::array<std::string, 4> candidates = {
      std::string(kDefaultPath), std::string("../") + kDefaultPath, std::string("../../") + kDefaultPath,
      std::string("../../../") + kDefaultPath};
  for (const std::string& path : candidates) {
    if (!std::filesystem::exists(path)) {
      continue;
    }
    std::snprintf(path_buffer_, sizeof(path_buffer_), "%s", path.c_str());
    return LoadMeshFromPath(path);
  }
  return false;
}

void MinimalSurfaceApp::CenterAndScaleToUnit(TriangleMesh* mesh) {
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

bool MinimalSurfaceApp::SolveCurrentMethod() {
  if (input_mesh_.empty()) {
    status_text_ = "No mesh is loaded.";
    return false;
  }
  std::string error;
  SolveStats stats;
  TriangleMesh solved;
  if (!SolveMinimalSurface(input_mesh_, topo_, method_, options_, &solved, &stats, &error)) {
    status_text_ = error;
    return false;
  }
  solved_mesh_ = std::move(solved);
  stats_ = stats;
  FocusCameraOnMesh(solved_mesh_);
  UploadRenderMesh();
  status_text_ = "Solve succeeded for " + mesh_path_;
  return true;
}

void MinimalSurfaceApp::UploadRenderMesh() {
  const std::vector<float> data = BuildInterleavedPosNormal(solved_mesh_);
  render_mesh_.set_geometry(data, solved_mesh_.indices);
}

void MinimalSurfaceApp::ResetToInput() {
  solved_mesh_ = input_mesh_;
  FocusCameraOnMesh(solved_mesh_);
  UploadRenderMesh();
  stats_ = SolveStats{};
  status_text_ = "Reset to input mesh.";
}

void MinimalSurfaceApp::FocusCameraOnMesh(const TriangleMesh& mesh) {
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

}  // namespace minimal05
