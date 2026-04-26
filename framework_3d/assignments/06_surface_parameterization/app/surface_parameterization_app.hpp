#pragma once

#include "app.hpp"
#include "camera.hpp"
#include "shader.hpp"

#include "../core/mesh_types.hpp"
#include "../core/parameterization_solver.hpp"
#include "../core/topology.hpp"

#include <glm/glm.hpp>

#include <string>

namespace param06 {

class SurfaceParameterizationApp : public framework3d::App {
 public:
  SurfaceParameterizationApp();
  ~SurfaceParameterizationApp() override;

 protected:
  void on_update(double dt_sec) override;
  void on_gui() override;
  void on_render() override;
  glm::vec4 background_color() const override;

 private:
  bool LoadMeshFromPath(const std::string& path);
  bool LoadDefaultAssets();
  bool LoadTextureFromPath(const std::string& path);
  bool SolveCurrentMethod();
  void UploadRenderMesh();
  void FocusCameraOnMesh(const TriangleMesh& mesh);
  void CenterAndScaleToUnit(TriangleMesh* mesh);
  void ReleaseGeometryGl();
  void ReleaseTextureGl();

  framework3d::OrbitCamera cam_;
  framework3d::ShaderProgram prog_;

  unsigned int vao_ = 0;
  unsigned int vbo_ = 0;
  unsigned int ebo_ = 0;
  std::size_t index_count_ = 0;
  unsigned int texture_ = 0;

  TriangleMesh input_mesh_;
  TriangleMesh solved_mesh_;
  MeshTopology topo_;
  ParameterizationMethod method_ = ParameterizationMethod::kUniformFloater;
  SolveOptions options_;
  SolveStats stats_;

  std::string mesh_path_;
  std::string texture_path_;
  std::string status_text_;
  char mesh_path_buffer_[1024] = {0};
  char texture_path_buffer_[1024] = {0};

  glm::vec4 clear_color_{0.08F, 0.08F, 0.10F, 1.0F};
  glm::vec3 light_dir_{0.35F, 0.85F, 0.40F};
};

}  // namespace param06
