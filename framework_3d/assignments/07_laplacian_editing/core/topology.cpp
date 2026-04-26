#include "topology.hpp"

#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>

namespace lapedit07 {
namespace {

void AddNeighbor(std::vector<std::vector<int>>* neighbors, int a, int b) {
  auto& na = (*neighbors)[static_cast<std::size_t>(a)];
  if (std::find(na.begin(), na.end(), b) == na.end()) {
    na.push_back(b);
  }
}

double SafeCotangent(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c) {
  const glm::vec3 u = a - c;
  const glm::vec3 v = b - c;
  const double dot_uv = static_cast<double>(glm::dot(u, v));
  const double area2 = static_cast<double>(glm::length(glm::cross(u, v)));
  if (area2 < 1.0e-12) {
    return 0.0;
  }
  return dot_uv / area2;
}

}  // namespace

std::uint64_t EncodeEdge(int a, int b) {
  const std::uint32_t lo = static_cast<std::uint32_t>(std::min(a, b));
  const std::uint32_t hi = static_cast<std::uint32_t>(std::max(a, b));
  return (static_cast<std::uint64_t>(lo) << 32U) | static_cast<std::uint64_t>(hi);
}

double CotangentWeight(const MeshTopology& topo, int vi, int vj) {
  const auto it = topo.edge_cotan_sum.find(EncodeEdge(vi, vj));
  if (it == topo.edge_cotan_sum.end()) {
    return 1.0;
  }
  return std::max(1.0e-8, 0.5 * it->second);
}

bool BuildTopology(const TriangleMesh& mesh, MeshTopology* out_topology, std::string* out_error) {
  if (out_topology == nullptr || mesh.empty()) {
    if (out_error != nullptr) {
      *out_error = "Topology output pointer is null or mesh is empty.";
    }
    return false;
  }
  MeshTopology topo;
  topo.neighbors.resize(mesh.positions.size());
  topo.vertex_faces.resize(mesh.positions.size());

  for (std::size_t fi = 0; fi + 2 < mesh.indices.size(); fi += 3) {
    const int a = static_cast<int>(mesh.indices[fi]);
    const int b = static_cast<int>(mesh.indices[fi + 1]);
    const int c = static_cast<int>(mesh.indices[fi + 2]);
    if (a < 0 || b < 0 || c < 0 || static_cast<std::size_t>(a) >= mesh.positions.size() ||
        static_cast<std::size_t>(b) >= mesh.positions.size() ||
        static_cast<std::size_t>(c) >= mesh.positions.size()) {
      if (out_error != nullptr) {
        *out_error = "Face index out of range while building topology.";
      }
      return false;
    }
    AddNeighbor(&topo.neighbors, a, b);
    AddNeighbor(&topo.neighbors, b, a);
    AddNeighbor(&topo.neighbors, b, c);
    AddNeighbor(&topo.neighbors, c, b);
    AddNeighbor(&topo.neighbors, c, a);
    AddNeighbor(&topo.neighbors, a, c);
    topo.vertex_faces[static_cast<std::size_t>(a)].push_back(static_cast<int>(fi / 3));
    topo.vertex_faces[static_cast<std::size_t>(b)].push_back(static_cast<int>(fi / 3));
    topo.vertex_faces[static_cast<std::size_t>(c)].push_back(static_cast<int>(fi / 3));

    ++topo.edge_count[EncodeEdge(a, b)];
    ++topo.edge_count[EncodeEdge(b, c)];
    ++topo.edge_count[EncodeEdge(c, a)];

    topo.edge_cotan_sum[EncodeEdge(a, b)] +=
        SafeCotangent(mesh.positions[a], mesh.positions[b], mesh.positions[c]);
    topo.edge_cotan_sum[EncodeEdge(b, c)] +=
        SafeCotangent(mesh.positions[b], mesh.positions[c], mesh.positions[a]);
    topo.edge_cotan_sum[EncodeEdge(c, a)] +=
        SafeCotangent(mesh.positions[c], mesh.positions[a], mesh.positions[b]);
  }

  for (const auto& kv : topo.edge_count) {
    if (kv.second != 1) {
      continue;
    }
    const int a = static_cast<int>(kv.first >> 32U);
    const int b = static_cast<int>(kv.first & 0xFFFFFFFFULL);
    topo.boundary_set.insert(a);
    topo.boundary_set.insert(b);
  }
  topo.boundary_vertices.assign(topo.boundary_set.begin(), topo.boundary_set.end());
  std::sort(topo.boundary_vertices.begin(), topo.boundary_vertices.end());

  topo.interior_vertices.reserve(mesh.positions.size());
  for (int i = 0; i < static_cast<int>(mesh.positions.size()); ++i) {
    if (topo.boundary_set.count(i) == 0U) {
      topo.interior_vertices.push_back(i);
    }
  }

  if (topo.boundary_vertices.empty()) {
    if (out_error != nullptr) {
      *out_error = "No boundary vertices detected.";
    }
    return false;
  }
  *out_topology = std::move(topo);
  if (out_error != nullptr) {
    out_error->clear();
  }
  return true;
}

}  // namespace lapedit07
