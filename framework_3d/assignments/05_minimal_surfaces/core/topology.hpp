#pragma once

#include "mesh_types.hpp"

#include <cstddef>
#include <unordered_set>
#include <vector>

namespace minimal05 {

struct MeshTopology {
  std::vector<std::vector<int>> neighbors;
  std::vector<int> boundary_vertices;
  std::vector<int> interior_vertices;
  std::unordered_set<int> boundary_set;
};

bool BuildTopology(const TriangleMesh& mesh, MeshTopology* out_topology);

}  // namespace minimal05
