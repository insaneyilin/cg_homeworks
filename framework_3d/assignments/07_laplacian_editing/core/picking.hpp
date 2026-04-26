#pragma once

#include "mesh_types.hpp"

#include <glm/glm.hpp>

namespace lapedit07 {

struct PickResult {
  int vertex_index = -1;
  float pixel_distance = 0.0F;
  float depth01 = 1.0F;
};

PickResult PickVertexScreenSpace(const TriangleMesh& mesh, const glm::mat4& view,
                                 const glm::mat4& projection, int fb_width, int fb_height,
                                 const glm::vec2& mouse_pos_pixels, float max_pixel_radius);

}  // namespace lapedit07
