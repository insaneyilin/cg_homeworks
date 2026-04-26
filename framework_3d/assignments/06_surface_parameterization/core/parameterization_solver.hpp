#pragma once

#include "mesh_types.hpp"
#include "topology.hpp"

#include <string>

namespace param06 {

enum class ParameterizationMethod {
  kUniformFloater = 0,
  kCotangentFloater = 1,
  kMvcFloater = 2,
  kArap = 3,
};

enum class BoundaryShape {
  kCircle = 0,
  kSquare = 1,
};

struct SolveOptions {
  BoundaryShape boundary_shape = BoundaryShape::kCircle;
  int max_iterations = 25;
  float tolerance = 1.0e-6F;
};

struct SolveStats {
  ParameterizationMethod method = ParameterizationMethod::kUniformFloater;
  int iterations = 0;
  double elapsed_ms = 0.0;
  double initial_energy = 0.0;
  double final_energy = 0.0;
  bool converged = false;
  std::string note;
};

bool SolveParameterization(const TriangleMesh& input, const MeshTopology& topo,
                           ParameterizationMethod method, const SolveOptions& options,
                           TriangleMesh* out_mesh, SolveStats* out_stats,
                           std::string* out_error);

}  // namespace param06
