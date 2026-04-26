#include "normal_util.hpp"

#include <glm/geometric.hpp>

#include <vector>

namespace minimal05 {

std::vector<float> BuildInterleavedPosNormal(const TriangleMesh& mesh) {
  std::vector<glm::vec3> normals(mesh.positions.size(), glm::vec3(0.0F));
  for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    const unsigned int ia = mesh.indices[i];
    const unsigned int ib = mesh.indices[i + 1];
    const unsigned int ic = mesh.indices[i + 2];
    const glm::vec3& a = mesh.positions[ia];
    const glm::vec3& b = mesh.positions[ib];
    const glm::vec3& c = mesh.positions[ic];
    const glm::vec3 fn = glm::cross(b - a, c - a);
    normals[ia] += fn;
    normals[ib] += fn;
    normals[ic] += fn;
  }

  std::vector<float> out;
  out.reserve(mesh.positions.size() * 6U);
  for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
    glm::vec3 n = normals[i];
    const float len2 = glm::dot(n, n);
    if (len2 > 1.0e-12F) {
      n = glm::normalize(n);
    } else {
      n = glm::vec3(0.0F, 1.0F, 0.0F);
    }
    const glm::vec3& p = mesh.positions[i];
    out.push_back(p.x);
    out.push_back(p.y);
    out.push_back(p.z);
    out.push_back(n.x);
    out.push_back(n.y);
    out.push_back(n.z);
  }
  return out;
}

}  // namespace minimal05
