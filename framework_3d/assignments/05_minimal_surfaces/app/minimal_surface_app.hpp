#pragma once

#include "app.hpp"
#include "camera.hpp"
#include "mesh.hpp"
#include "shader.hpp"

#include "../core/mesh_types.hpp"
#include "../core/minimal_surface_solver.hpp"
#include "../core/topology.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace minimal05 {

class MinimalSurfaceApp : public framework3d::App {
 public:
  MinimalSurfaceApp();

 protected:
  void on_update(double dt_sec) override;
  void on_gui() override;
  void on_render() override;
  glm::vec4 background_color() const override;

 private:
  bool LoadMeshFromPath(const std::string& path);
  bool LoadDefaultMesh();
  bool SolveCurrentMethod();
  void UploadRenderMesh();
  void ResetToInput();
  void CenterAndScaleToUnit(TriangleMesh* mesh);
  void FocusCameraOnMesh(const TriangleMesh& mesh);

  framework3d::OrbitCamera cam_;
  framework3d::Mesh render_mesh_;
  framework3d::ShaderProgram prog_;

  TriangleMesh input_mesh_;
  TriangleMesh solved_mesh_;
  MeshTopology topo_;
  SolveMethod method_ = SolveMethod::kLocalIterative;
  SolveOptions options_;
  SolveStats stats_;

  std::string mesh_path_;
  std::string status_text_;
  char path_buffer_[1024] = {0};

  glm::vec4 clear_color_{0.08F, 0.08F, 0.10F, 1.0F};
  glm::vec3 base_color_{0.70F, 0.72F, 0.82F};
  glm::vec3 light_dir_{0.35F, 0.85F, 0.40F};
};

}  // namespace minimal05
