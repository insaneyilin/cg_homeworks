#include "topology.hpp"

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <utility>

namespace minimal05 {
namespace {

std::uint64_t EncodeEdge(int a, int b) {
  const std::uint32_t lo = static_cast<std::uint32_t>(std::min(a, b));
  const std::uint32_t hi = static_cast<std::uint32_t>(std::max(a, b));
  return (static_cast<std::uint64_t>(lo) << 32U) | static_cast<std::uint64_t>(hi);
}

void AddNeighbor(std::vector<std::vector<int>>* neighbors, int a, int b) {
  auto& na = (*neighbors)[static_cast<std::size_t>(a)];
  if (std::find(na.begin(), na.end(), b) == na.end()) {
    na.push_back(b);
  }
}

}  // namespace

bool BuildTopology(const TriangleMesh& mesh, MeshTopology* out_topology) {
  if (out_topology == nullptr || mesh.empty()) {
    return false;
  }

  MeshTopology topo;
  topo.neighbors.resize(mesh.positions.size());
  std::unordered_map<std::uint64_t, int> edge_count;
  edge_count.reserve(mesh.indices.size());

  for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    const int a = static_cast<int>(mesh.indices[i]);
    const int b = static_cast<int>(mesh.indices[i + 1]);
    const int c = static_cast<int>(mesh.indices[i + 2]);

    AddNeighbor(&topo.neighbors, a, b);
    AddNeighbor(&topo.neighbors, b, a);
    AddNeighbor(&topo.neighbors, b, c);
    AddNeighbor(&topo.neighbors, c, b);
    AddNeighbor(&topo.neighbors, c, a);
    AddNeighbor(&topo.neighbors, a, c);

    ++edge_count[EncodeEdge(a, b)];
    ++edge_count[EncodeEdge(b, c)];
    ++edge_count[EncodeEdge(c, a)];
  }

  for (const auto& kv : edge_count) {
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

  *out_topology = std::move(topo);
  return true;
}

}  // namespace minimal05
