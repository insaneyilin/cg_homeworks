#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace framework3d {

// Right-handed orbit camera around a focal point (y-up).
class OrbitCamera {
 public:
  void set_aspect(float aspect);
  void set_focal(const glm::vec3& focal);
  void set_distance(float d);
  void add_distance(float delta);
  void orbit(float yaw_delta, float pitch_delta);
  void orbit_axis_angle(const glm::vec3& world_axis, float angle_rad);
  void pan(float right_delta, float up_delta);

  glm::mat4 view() const;
  glm::mat4 projection() const;

  glm::vec3 focal() const { return focal_; }
  float distance() const { return distance_; }
  float yaw() const { return glm::yaw(rotation_); }
  float pitch() const { return glm::pitch(rotation_); }

 private:
  glm::vec3 focal_{0.0F, 0.0F, 0.0F};
  float distance_ = 4.0F;
  glm::quat rotation_ = glm::quat(glm::vec3(0.35F, 0.6F, 0.0F));
  float fov_deg_ = 50.0F;
  float aspect_ = 16.0F / 9.0F;
  float z_near_ = 0.05F;
  float z_far_ = 200.0F;
};

}  // namespace framework3d
