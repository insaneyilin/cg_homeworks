#pragma once

#include <glm/glm.hpp>

#include <cstddef>
#include <vector>

namespace minimal05 {

struct TriangleMesh {
  std::vector<glm::vec3> positions;
  std::vector<unsigned int> indices;

  std::size_t vertex_count() const { return positions.size(); }
  std::size_t face_count() const { return indices.size() / 3; }
  bool empty() const { return positions.empty() || indices.empty(); }
};

}  // namespace minimal05
