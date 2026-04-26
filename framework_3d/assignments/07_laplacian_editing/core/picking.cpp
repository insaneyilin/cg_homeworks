#include "picking.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <limits>

namespace lapedit07 {

PickResult PickVertexScreenSpace(const TriangleMesh& mesh, const glm::mat4& view,
                                 const glm::mat4& projection, int fb_width, int fb_height,
                                 const glm::vec2& mouse_pos_pixels, float max_pixel_radius) {
  PickResult best;
  if (mesh.positions.empty() || fb_width <= 0 || fb_height <= 0 || max_pixel_radius <= 0.0F) {
    return best;
  }

  const glm::vec4 viewport(0.0F, 0.0F, static_cast<float>(fb_width), static_cast<float>(fb_height));
  float best_score = std::numeric_limits<float>::infinity();
  for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
    const glm::vec3 p = glm::project(mesh.positions[i], view, projection, viewport);
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
      continue;
    }
    if (p.z < 0.0F || p.z > 1.0F) {
      continue;
    }
    const glm::vec2 screen_pos(p.x, static_cast<float>(fb_height) - p.y);
    const glm::vec2 d = screen_pos - mouse_pos_pixels;
    const float px_dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (px_dist > max_pixel_radius) {
      continue;
    }
    const float score = px_dist + p.z * 3.0F;
    if (score < best_score) {
      best_score = score;
      best.vertex_index = static_cast<int>(i);
      best.pixel_distance = px_dist;
      best.depth01 = p.z;
    }
  }
  return best;
}

}  // namespace lapedit07
