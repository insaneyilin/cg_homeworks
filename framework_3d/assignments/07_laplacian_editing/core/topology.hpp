#pragma once

#include "mesh_types.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace lapedit07 {

struct MeshTopology {
  std::vector<std::vector<int>> neighbors;
  std::vector<std::vector<int>> vertex_faces;
  std::vector<int> boundary_vertices;
  std::vector<int> interior_vertices;
  std::unordered_set<int> boundary_set;
  std::unordered_map<std::uint64_t, int> edge_count;
  std::unordered_map<std::uint64_t, double> edge_cotan_sum;
};

std::uint64_t EncodeEdge(int a, int b);
bool BuildTopology(const TriangleMesh& mesh, MeshTopology* out_topology, std::string* out_error);
double CotangentWeight(const MeshTopology& topo, int vi, int vj);

}  // namespace lapedit07
