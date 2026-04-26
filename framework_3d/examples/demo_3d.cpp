#include "app.hpp"
#include "camera.hpp"
#include "mesh.hpp"
#include "shader.hpp"

#include <imgui.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cstdio>
#include <exception>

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
  float ndl = max(dot(n, L), 0.0);
  float amb = 0.15;
  vec3 c = u_base_color * (amb + (1.0 - amb) * ndl);
  frag_color = vec4(c, 1.0);
}
)";

class DemoApp : public framework3d::App {
 public:
  DemoApp()
      : App("framework_3d demo", 1280, 720),
        mesh_(framework3d::Mesh::uv_sphere(48, 24)),
        prog_(kVertexGlsl, kFragmentGlsl) {}

 protected:
  void on_update(double dt_sec) override {
    rotate_y_ += static_cast<float>(dt_sec) * 0.35F;
    const float w = static_cast<float>(std::max(1, framebuffer_width()));
    const float h = static_cast<float>(std::max(1, framebuffer_height()));
    cam_.set_aspect(w / h);
  }

  glm::vec4 background_color() const override { return clear_color_; }

  void on_gui() override {
    ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
      if (io.MouseWheel != 0.0F) {
        cam_.add_distance(-io.MouseWheel * 0.45F);
      }
      if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        constexpr float kSens = 0.005F;
        cam_.orbit(io.MouseDelta.x * kSens, -io.MouseDelta.y * kSens);
      }
    }

    ImGui::Begin("Scene");
    ImGui::ColorEdit3("Clear color", &clear_color_.x);
    ImGui::ColorEdit3("Object color", &base_color_.x);
    ImGui::SliderFloat3("Light direction", &light_dir_.x, -1.0F, 1.0F);
    ImGui::Text("LMB drag: orbit. Mouse wheel: zoom (when UI does not capture).");
    ImGui::End();
  }

  void on_render() override {
    glm::mat4 model = glm::rotate(glm::mat4(1.0F), rotate_y_, glm::vec3(0.0F, 1.0F, 0.0F));
    glm::vec3 light = light_dir_;
    const float len = glm::length(light);
    if (len > 1.0e-4F) {
      light /= len;
    } else {
      light = glm::vec3(0.35F, 0.85F, 0.4F);
    }

    prog_.use();
    prog_.set_mat4("u_model", model);
    prog_.set_mat4("u_view", cam_.view());
    prog_.set_mat4("u_proj", cam_.projection());
    prog_.set_vec3("u_light_dir", light);
    prog_.set_vec3("u_base_color", base_color_);
    mesh_.draw();
  }

 private:
  framework3d::OrbitCamera cam_;
  framework3d::Mesh mesh_;
  framework3d::ShaderProgram prog_;
  glm::vec4 clear_color_{0.08F, 0.08F, 0.10F, 1.0F};
  glm::vec3 base_color_{0.75F, 0.55F, 0.35F};
  glm::vec3 light_dir_{0.35F, 0.85F, 0.4F};
  float rotate_y_ = 0.0F;
};

}  // namespace

int main() {
  try {
    DemoApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
  }
}
