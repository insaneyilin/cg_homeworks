#include "camera.hpp"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace framework3d {

void OrbitCamera::set_aspect(float aspect) { aspect_ = std::max(0.01F, aspect); }

void OrbitCamera::set_focal(const glm::vec3& focal) { focal_ = focal; }

void OrbitCamera::set_distance(float d) { distance_ = std::max(0.05F, d); }

void OrbitCamera::add_distance(float delta) { set_distance(distance_ + delta); }

void OrbitCamera::orbit(float yaw_delta, float pitch_delta) {
  const glm::vec3 world_up(0.0F, 1.0F, 0.0F);
  const glm::vec3 forward =
      glm::normalize(-(glm::mat3_cast(rotation_) * glm::vec3(0.0F, 0.0F, 1.0F)));
  glm::vec3 right = glm::cross(forward, world_up);
  const float right_len = glm::length(right);
  if (right_len > 1.0e-6F) {
    right /= right_len;
  } else {
    right = glm::vec3(1.0F, 0.0F, 0.0F);
  }
  const glm::quat q_yaw = glm::angleAxis(yaw_delta, world_up);
  const glm::quat q_pitch = glm::angleAxis(pitch_delta, right);
  rotation_ = glm::normalize(q_pitch * q_yaw * rotation_);
}

void OrbitCamera::orbit_axis_angle(const glm::vec3& world_axis, float angle_rad) {
  const float axis_len = glm::length(world_axis);
  if (axis_len < 1.0e-6F || std::abs(angle_rad) < 1.0e-7F) {
    return;
  }
  const glm::vec3 axis = world_axis / axis_len;
  const glm::quat q = glm::angleAxis(angle_rad, axis);
  rotation_ = glm::normalize(q * rotation_);
}

void OrbitCamera::pan(float right_delta, float up_delta) {
  const glm::vec3 eye = focal_ + glm::mat3_cast(rotation_) * glm::vec3(0.0F, 0.0F, distance_);
  const glm::vec3 forward = glm::normalize(focal_ - eye);
  const glm::vec3 world_up(0.0F, 1.0F, 0.0F);
  glm::vec3 right = glm::cross(forward, world_up);
  const float right_len = glm::length(right);
  if (right_len > 1.0e-6F) {
    right /= right_len;
  } else {
    right = glm::vec3(1.0F, 0.0F, 0.0F);
  }
  glm::vec3 up = glm::cross(right, forward);
  const float up_len = glm::length(up);
  if (up_len > 1.0e-6F) {
    up /= up_len;
  } else {
    up = world_up;
  }
  focal_ += right * right_delta + up * up_delta;
}

glm::mat4 OrbitCamera::view() const {
  const glm::vec3 eye = focal_ + glm::mat3_cast(rotation_) * glm::vec3(0.0F, 0.0F, distance_);
  glm::vec3 up = glm::mat3_cast(rotation_) * glm::vec3(0.0F, 1.0F, 0.0F);
  if (glm::length(up) < 1.0e-6F) {
    up = glm::vec3(0.0F, 1.0F, 0.0F);
  }
  return glm::lookAt(eye, focal_, up);
}

glm::mat4 OrbitCamera::projection() const {
  return glm::perspective(glm::radians(fov_deg_), aspect_, z_near_, z_far_);
}

}  // namespace framework3d
