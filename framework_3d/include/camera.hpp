#pragma once

#include <glm/glm.hpp>

namespace framework3d {

// Right-handed orbit camera around a focal point (y-up).
class OrbitCamera {
 public:
  void set_aspect(float aspect);
  void set_distance(float d);
  void add_distance(float delta);
  void orbit(float yaw_delta, float pitch_delta);

  glm::mat4 view() const;
  glm::mat4 projection() const;

  glm::vec3 focal() const { return focal_; }
  float distance() const { return distance_; }
  float yaw() const { return yaw_; }
  float pitch() const { return pitch_; }

 private:
  glm::vec3 focal_{0.0F, 0.0F, 0.0F};
  float distance_ = 4.0F;
  float yaw_ = 0.6F;
  float pitch_ = 0.35F;
  float fov_deg_ = 50.0F;
  float aspect_ = 16.0F / 9.0F;
  float z_near_ = 0.05F;
  float z_far_ = 200.0F;
};

}  // namespace framework3d
