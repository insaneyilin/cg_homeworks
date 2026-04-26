#pragma once

#include "app.hpp"
#include "camera.hpp"
#include "shader.hpp"

#include "../core/laplacian_solver.hpp"
#include "../core/mesh_types.hpp"
#include "../core/selection.hpp"
#include "../core/topology.hpp"

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

namespace lapedit07 {

class LaplacianEditingApp : public framework3d::App {
 public:
  LaplacianEditingApp();
  ~LaplacianEditingApp() override;

 protected:
  void on_update(double dt_sec) override;
  void on_gui() override;
  void on_render() override;
  glm::vec4 background_color() const override;

 private:
  bool LoadMeshFromPath(const std::string& path);
  bool LoadDefaultMesh();
  bool SolveCurrentEdit();
  void ResetMeshAndSelection();
  void UploadMeshGeometry();
  void UploadSelectionPoints();
  void ReleaseGlObjects();
  void FocusCameraOnMesh(const TriangleMesh& mesh);
  void CenterAndScaleToUnit(TriangleMesh* mesh);
  void HandleMouseInteractions();
  bool BeginHandleDrag(const glm::vec2& mouse_pos);
  bool UpdateHandleDrag(const glm::vec2& mouse_pos);
  glm::vec3 UnprojectWithDepth(const glm::vec2& mouse_pos, float depth01) const;
  glm::vec2 ToFramebufferMousePos(const glm::vec2& imgui_mouse_pos) const;

  framework3d::OrbitCamera cam_;
  framework3d::ShaderProgram mesh_prog_;
  framework3d::ShaderProgram point_prog_;

  unsigned int mesh_vao_ = 0;
  unsigned int mesh_vbo_ = 0;
  unsigned int mesh_ebo_ = 0;
  std::size_t mesh_index_count_ = 0;

  unsigned int fixed_vao_ = 0;
  unsigned int fixed_vbo_ = 0;
  unsigned int handle_vao_ = 0;
  unsigned int handle_vbo_ = 0;
  int fixed_count_ = 0;
  int handle_count_ = 0;
  unsigned int hover_vao_ = 0;
  unsigned int hover_vbo_ = 0;
  int hover_count_ = 0;

  TriangleMesh rest_mesh_;
  TriangleMesh deformed_mesh_;
  MeshTopology topo_;
  SelectionState selection_;
  std::unordered_map<int, glm::vec3> handle_targets_;
  SolveOptions solve_options_;
  SolveStats solve_stats_;
  EditMode mode_ = EditMode::kSelectFixed;

  std::string mesh_path_;
  std::string status_text_;
  char mesh_path_buffer_[1024] = {0};

  int active_drag_vertex_ = -1;
  float active_drag_depth_ = 0.5F;
  int hover_vertex_ = -1;

  glm::vec4 clear_color_{0.08F, 0.08F, 0.10F, 1.0F};
  glm::vec3 mesh_color_{0.70F, 0.72F, 0.82F};
  glm::vec3 light_dir_{0.35F, 0.85F, 0.40F};
  glm::vec3 orbit_center_{0.0F, 0.0F, 0.0F};
};

}  // namespace lapedit07
