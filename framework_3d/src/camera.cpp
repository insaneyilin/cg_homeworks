#include "camera.hpp"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace framework3d {

void OrbitCamera::set_aspect(float aspect) { aspect_ = std::max(0.01F, aspect); }

void OrbitCamera::set_distance(float d) { distance_ = std::max(0.05F, d); }

void OrbitCamera::add_distance(float delta) { set_distance(distance_ + delta); }

void OrbitCamera::orbit(float yaw_delta, float pitch_delta) {
  yaw_ += yaw_delta;
  pitch_ += pitch_delta;
  const float limit = 1.55F;
  pitch_ = std::clamp(pitch_, -limit, limit);
}

glm::mat4 OrbitCamera::view() const {
  const float cp = std::cos(pitch_);
  const float sp = std::sin(pitch_);
  const float cy = std::cos(yaw_);
  const float sy = std::sin(yaw_);
  glm::vec3 offset(cp * sy, sp, cp * cy);
  glm::vec3 eye = focal_ + distance_ * offset;
  return glm::lookAt(eye, focal_, glm::vec3(0.0F, 1.0F, 0.0F));
}

glm::mat4 OrbitCamera::projection() const {
  return glm::perspective(glm::radians(fov_deg_), aspect_, z_near_, z_far_);
}

}  // namespace framework3d
