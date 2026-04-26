#include "surface_parameterization_app.hpp"

#include "../core/mesh_io.hpp"
#include "../core/normal_util.hpp"
#include "../core/texture_bmp.hpp"
#include "../core/topology.hpp"
#include "gl_headers.hpp"

#include <imgui.h>

#include <glm/geometric.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

namespace param06 {
namespace {

const char* kVertexGlsl = R"(
#version 150
uniform mat4 u_model;
uniform mat4 u_view;
uniform mat4 u_proj;
in vec3 a_pos;
in vec3 a_nrm;
in vec2 a_uv;
out vec3 v_world_nrm;
out vec2 v_uv;
void main() {
  v_world_nrm = mat3(u_model) * a_nrm;
  v_uv = a_uv;
  gl_Position = u_proj * u_view * u_model * vec4(a_pos, 1.0);
}
)";

const char* kFragmentGlsl = R"(
#version 150
in vec3 v_world_nrm;
in vec2 v_uv;
uniform vec3 u_light_dir;
uniform sampler2D u_tex;
out vec4 frag_color;
void main() {
  vec3 n = normalize(v_world_nrm);
  vec3 L = normalize(-u_light_dir);
  float ndl = abs(dot(n, L));
  vec3 tex = texture(u_tex, v_uv).rgb;
  float amb = 0.2;
  vec3 c = tex * (amb + (1.0 - amb) * ndl);
  frag_color = vec4(c, 1.0);
}
)";

constexpr char kDefaultMeshPath[] =
    "homeworks/06_surface_parameterization/data/Nefertiti_face.obj";
constexpr char kDefaultTexturePath[] =
    "homeworks/06_surface_parameterization/data/texture_test.bmp";

const char* MethodName(ParameterizationMethod method) {
  switch (method) {
    case ParameterizationMethod::kUniformFloater:
      return "uniform_floater";
    case ParameterizationMethod::kCotangentFloater:
      return "cotangent_floater";
    case ParameterizationMethod::kMvcFloater:
      return "mvc_floater";
    case ParameterizationMethod::kArap:
      return "arap";
  }
  return "unknown";
}

}  // namespace

SurfaceParameterizationApp::SurfaceParameterizationApp()
    : framework3d::App("Homework 06 - Surface Parameterization", 1360, 840),
      prog_(kVertexGlsl, kFragmentGlsl) {
  options_.max_iterations = 25;
  options_.tolerance = 1.0e-6F;
  options_.boundary_shape = BoundaryShape::kCircle;
  std::snprintf(mesh_path_buffer_, sizeof(mesh_path_buffer_), "%s", kDefaultMeshPath);
  std::snprintf(texture_path_buffer_, sizeof(texture_path_buffer_), "%s", kDefaultTexturePath);
  mesh_path_ = kDefaultMeshPath;
  texture_path_ = kDefaultTexturePath;
  if (!LoadDefaultAssets()) {
    status_text_ = "Failed to load default mesh or texture.";
  } else {
    SolveCurrentMethod();
  }
}

SurfaceParameterizationApp::~SurfaceParameterizationApp() {
  ReleaseGeometryGl();
  ReleaseTextureGl();
}

void SurfaceParameterizationApp::on_update(double /*dt_sec*/) {
  const float w = static_cast<float>(std::max(1, framebuffer_width()));
  const float h = static_cast<float>(std::max(1, framebuffer_height()));
  cam_.set_aspect(w / h);
}

glm::vec4 SurfaceParameterizationApp::background_color() const { return clear_color_; }

void SurfaceParameterizationApp::on_gui() {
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

  ImGui::Begin("Surface Parameterization");
  ImGui::InputText("OBJ path", mesh_path_buffer_, sizeof(mesh_path_buffer_));
  if (ImGui::Button("Load Mesh")) {
    LoadMeshFromPath(std::string(mesh_path_buffer_));
  }
  ImGui::InputText("Texture path", texture_path_buffer_, sizeof(texture_path_buffer_));
  if (ImGui::Button("Load Texture")) {
    LoadTextureFromPath(std::string(texture_path_buffer_));
  }
  ImGui::Separator();

  int method_idx = static_cast<int>(method_);
  ImGui::RadioButton("Uniform Floater", &method_idx,
                     static_cast<int>(ParameterizationMethod::kUniformFloater));
  ImGui::RadioButton("Cotangent Floater", &method_idx,
                     static_cast<int>(ParameterizationMethod::kCotangentFloater));
  ImGui::RadioButton("MVC Floater", &method_idx,
                     static_cast<int>(ParameterizationMethod::kMvcFloater));
  ImGui::RadioButton("ARAP (free boundary)", &method_idx,
                     static_cast<int>(ParameterizationMethod::kArap));
  method_ = static_cast<ParameterizationMethod>(method_idx);

  int boundary_idx = static_cast<int>(options_.boundary_shape);
  ImGui::RadioButton("Boundary: Circle", &boundary_idx, static_cast<int>(BoundaryShape::kCircle));
  ImGui::SameLine();
  ImGui::RadioButton("Boundary: Square", &boundary_idx, static_cast<int>(BoundaryShape::kSquare));
  options_.boundary_shape = static_cast<BoundaryShape>(boundary_idx);

  ImGui::SliderInt("Max iterations (ARAP)", &options_.max_iterations, 3, 200);
  ImGui::SliderFloat("Tolerance", &options_.tolerance, 1.0e-8F, 1.0e-3F, "%.1e",
                     ImGuiSliderFlags_Logarithmic);
  if (ImGui::Button("Run Parameterization")) {
    SolveCurrentMethod();
  }

  ImGui::Separator();
  ImGui::Text("Vertices: %d", static_cast<int>(input_mesh_.vertex_count()));
  ImGui::Text("Faces: %d", static_cast<int>(input_mesh_.face_count()));
  ImGui::Text("Boundary vertices: %d", static_cast<int>(topo_.boundary_vertices.size()));
  ImGui::Text("Boundary loop size: %d", static_cast<int>(topo_.boundary_loop.size()));
  ImGui::Text("Method: %s", MethodName(method_));
  ImGui::Text("Elapsed: %.3f ms", stats_.elapsed_ms);
  ImGui::Text("Iterations: %d", stats_.iterations);
  ImGui::Text("Converged: %s", stats_.converged ? "yes" : "no");
  ImGui::Text("Energy (initial/final): %.6e / %.6e", stats_.initial_energy, stats_.final_energy);
  ImGui::TextWrapped("Note: %s", stats_.note.c_str());
  ImGui::TextWrapped("Status: %s", status_text_.c_str());
  ImGui::ColorEdit3("Clear color", &clear_color_.x);
  ImGui::SliderFloat3("Light direction", &light_dir_.x, -1.0F, 1.0F);
  ImGui::Text("LMB drag: orbit. RMB drag: pan. Mouse wheel: zoom.");
  ImGui::End();
}

void SurfaceParameterizationApp::on_render() {
  if (vao_ == 0 || index_count_ == 0 || texture_ == 0) {
    return;
  }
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
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture_);
  const int tex_loc = glGetUniformLocation(prog_.id(), "u_tex");
  if (tex_loc >= 0) {
    glUniform1i(tex_loc, 0);
  }
  glDisable(GL_CULL_FACE);
  glBindVertexArray(vao_);
  glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(index_count_), GL_UNSIGNED_INT, nullptr);
  glBindVertexArray(0);
  glEnable(GL_CULL_FACE);
}

bool SurfaceParameterizationApp::LoadMeshFromPath(const std::string& path) {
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
  input_mesh_ = std::move(mesh);
  solved_mesh_ = input_mesh_;
  topo_ = std::move(topo);
  mesh_path_ = path;
  status_text_ = "Mesh loaded.";
  FocusCameraOnMesh(solved_mesh_);
  UploadRenderMesh();
  return true;
}

bool SurfaceParameterizationApp::LoadTextureFromPath(const std::string& path) {
  RgbImage img;
  std::string error;
  if (!LoadBmp24(path, &img, &error)) {
    status_text_ = error;
    return false;
  }
  ReleaseTextureGl();
  glGenTextures(1, &texture_);
  glBindTexture(GL_TEXTURE_2D, texture_);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, img.width, img.height, 0, GL_RGB, GL_UNSIGNED_BYTE,
               img.pixels_rgb.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, 0);
  texture_path_ = path;
  status_text_ = "Texture loaded.";
  return true;
}

bool SurfaceParameterizationApp::LoadDefaultAssets() {
  const std::array<std::string, 4> prefixes = {"", "../", "../../", "../../../"};
  bool loaded_mesh = false;
  for (const std::string& pref : prefixes) {
    const std::string path = pref + std::string(kDefaultMeshPath);
    if (!std::filesystem::exists(path)) {
      continue;
    }
    std::snprintf(mesh_path_buffer_, sizeof(mesh_path_buffer_), "%s", path.c_str());
    loaded_mesh = LoadMeshFromPath(path);
    if (loaded_mesh) {
      break;
    }
  }
  bool loaded_tex = false;
  for (const std::string& pref : prefixes) {
    const std::string path = pref + std::string(kDefaultTexturePath);
    if (!std::filesystem::exists(path)) {
      continue;
    }
    std::snprintf(texture_path_buffer_, sizeof(texture_path_buffer_), "%s", path.c_str());
    loaded_tex = LoadTextureFromPath(path);
    if (loaded_tex) {
      break;
    }
  }
  return loaded_mesh && loaded_tex;
}

bool SurfaceParameterizationApp::SolveCurrentMethod() {
  if (input_mesh_.empty()) {
    status_text_ = "No mesh is loaded.";
    return false;
  }
  TriangleMesh solved;
  SolveStats stats;
  std::string error;
  if (!SolveParameterization(input_mesh_, topo_, method_, options_, &solved, &stats, &error)) {
    status_text_ = error;
    return false;
  }
  solved_mesh_ = std::move(solved);
  stats_ = stats;
  FocusCameraOnMesh(solved_mesh_);
  UploadRenderMesh();
  status_text_ = "Parameterization succeeded on " + mesh_path_;
  return true;
}

void SurfaceParameterizationApp::UploadRenderMesh() {
  const std::vector<float> data = BuildInterleavedPosNormalUv(solved_mesh_);
  ReleaseGeometryGl();
  index_count_ = solved_mesh_.indices.size();
  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glGenBuffers(1, &ebo_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<ptrdiff_t>(data.size() * sizeof(float)), data.data(),
               GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<ptrdiff_t>(solved_mesh_.indices.size() * sizeof(unsigned int)),
               solved_mesh_.indices.data(), GL_STATIC_DRAW);
  constexpr int stride = 8 * static_cast<int>(sizeof(float));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(3 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(6 * sizeof(float)));
  glBindVertexArray(0);
}

void SurfaceParameterizationApp::ReleaseGeometryGl() {
  if (ebo_ != 0) {
    glDeleteBuffers(1, &ebo_);
    ebo_ = 0;
  }
  if (vbo_ != 0) {
    glDeleteBuffers(1, &vbo_);
    vbo_ = 0;
  }
  if (vao_ != 0) {
    glDeleteVertexArrays(1, &vao_);
    vao_ = 0;
  }
  index_count_ = 0;
}

void SurfaceParameterizationApp::ReleaseTextureGl() {
  if (texture_ != 0) {
    glDeleteTextures(1, &texture_);
    texture_ = 0;
  }
}

void SurfaceParameterizationApp::CenterAndScaleToUnit(TriangleMesh* mesh) {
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

void SurfaceParameterizationApp::FocusCameraOnMesh(const TriangleMesh& mesh) {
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

}  // namespace param06
