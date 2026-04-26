#pragma once

#include "mesh_types.hpp"
#include "topology.hpp"

#include <string>

namespace minimal05 {

enum class SolveMethod {
  kLocalIterative = 0,
  kGlobalHarmonic = 1,
};

struct SolveOptions {
  int max_iterations = 300;
  float tolerance = 1.0e-5F;
};

struct SolveStats {
  SolveMethod method = SolveMethod::kLocalIterative;
  int iterations = 0;
  double elapsed_ms = 0.0;
  double max_displacement = 0.0;
  bool converged = false;
  std::string note;
};

bool SolveMinimalSurface(const TriangleMesh& input, const MeshTopology& topo,
                         SolveMethod method, const SolveOptions& options,
                         TriangleMesh* out_mesh, SolveStats* out_stats,
                         std::string* out_error);

}  // namespace minimal05
