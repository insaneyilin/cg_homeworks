#pragma once

#include "mesh_types.hpp"
#include "selection.hpp"
#include "topology.hpp"

#include <string>
#include <unordered_map>

namespace lapedit07 {

enum class LaplacianWeightMode {
  kUniform = 0,
  kCotangent = 1,
};

struct SolveOptions {
  LaplacianWeightMode weight_mode = LaplacianWeightMode::kCotangent;
  bool use_rotation_invariant = true;
  int max_iterations = 15;
  float tolerance = 1.0e-5F;
  float constraint_weight = 2000.0F;
};

struct SolveStats {
  int iterations = 0;
  double elapsed_ms = 0.0;
  bool converged = false;
  double max_displacement = 0.0;
  std::string note;
};

bool SolveLaplacianEditing(const TriangleMesh& rest_mesh, const MeshTopology& topo,
                           const SelectionState& selection,
                           const std::unordered_map<int, glm::vec3>& handle_targets,
                           const SolveOptions& options, TriangleMesh* out_deformed,
                           SolveStats* out_stats, std::string* out_error);

}  // namespace lapedit07
