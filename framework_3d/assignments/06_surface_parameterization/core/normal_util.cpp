#include "normal_util.hpp"

#include <glm/geometric.hpp>

#include <vector>

namespace param06 {

std::vector<float> BuildInterleavedPosNormalUv(const TriangleMesh& mesh) {
  std::vector<glm::vec3> normals(mesh.positions.size(), glm::vec3(0.0F));
  for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    const unsigned int ia = mesh.indices[i];
    const unsigned int ib = mesh.indices[i + 1];
    const unsigned int ic = mesh.indices[i + 2];
    const glm::vec3& a = mesh.positions[ia];
    const glm::vec3& b = mesh.positions[ib];
    const glm::vec3& c = mesh.positions[ic];
    const glm::vec3 n = glm::cross(b - a, c - a);
    normals[ia] += n;
    normals[ib] += n;
    normals[ic] += n;
  }
  for (glm::vec3& n : normals) {
    const float len = glm::length(n);
    if (len > 1.0e-12F) {
      n /= len;
    } else {
      n = glm::vec3(0.0F, 1.0F, 0.0F);
    }
  }

  std::vector<float> out;
  out.reserve(mesh.positions.size() * 8U);
  for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
    const glm::vec3 p = mesh.positions[i];
    const glm::vec3 n = normals[i];
    glm::vec2 uv(0.0F);
    if (i < mesh.texcoords.size()) {
      uv = mesh.texcoords[i];
    }
    out.push_back(p.x);
    out.push_back(p.y);
    out.push_back(p.z);
    out.push_back(n.x);
    out.push_back(n.y);
    out.push_back(n.z);
    out.push_back(uv.x);
    out.push_back(uv.y);
  }
  return out;
}

}  // namespace param06
