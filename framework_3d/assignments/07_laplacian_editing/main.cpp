#include "app/laplacian_editing_app.hpp"
#include "core/laplacian_solver.hpp"
#include "core/mesh_io.hpp"
#include "core/selection.hpp"
#include "core/topology.hpp"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

namespace {

int RunBenchmark(const std::string& path) {
  lapedit07::TriangleMesh mesh;
  std::string error;
  if (!lapedit07::LoadObjMesh(path, &mesh, &error)) {
    std::fprintf(stderr, "Benchmark load failed: %s\n", error.c_str());
    return 1;
  }
  lapedit07::MeshTopology topo;
  if (!lapedit07::BuildTopology(mesh, &topo, &error)) {
    std::fprintf(stderr, "Benchmark topology failed: %s\n", error.c_str());
    return 1;
  }
  if (topo.interior_vertices.empty() || topo.boundary_vertices.empty()) {
    std::fprintf(stderr, "Benchmark mesh lacks required interior/boundary vertices.\n");
    return 1;
  }

  lapedit07::SelectionState selection;
  const int fixed_count = std::min(25, static_cast<int>(topo.boundary_vertices.size()));
  for (int i = 0; i < fixed_count; ++i) {
    selection.fixed_vertices.insert(topo.boundary_vertices[static_cast<std::size_t>(i)]);
  }
  const int handle = topo.interior_vertices[static_cast<std::size_t>(topo.interior_vertices.size() / 2)];
  selection.handle_vertices.insert(handle);
  std::unordered_map<int, glm::vec3> handle_targets;
  handle_targets[handle] = mesh.positions[static_cast<std::size_t>(handle)] + glm::vec3(0.2F, 0.0F, 0.0F);

  const std::vector<bool> ri_modes = {false, true};
  for (bool use_ri : ri_modes) {
    lapedit07::SolveOptions options;
    options.weight_mode = lapedit07::LaplacianWeightMode::kCotangent;
    options.use_rotation_invariant = use_ri;
    options.max_iterations = 20;
    options.tolerance = 1.0e-5F;
    options.constraint_weight = 2000.0F;

    lapedit07::TriangleMesh solved;
    lapedit07::SolveStats stats;
    if (!lapedit07::SolveLaplacianEditing(mesh, topo, selection, handle_targets, options, &solved, &stats,
                                          &error)) {
      std::fprintf(stderr, "Benchmark solve failed: %s\n", error.c_str());
      return 1;
    }
    std::printf("mode=%s elapsed_ms=%.6f iterations=%d converged=%s max_disp=%.9e fixed=%zu handle=%zu\n",
                use_ri ? "ri" : "base", stats.elapsed_ms, stats.iterations,
                stats.converged ? "true" : "false", stats.max_displacement,
                selection.fixed_vertices.size(), selection.handle_vertices.size());
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc >= 3 && std::string(argv[1]) == "--benchmark") {
      return RunBenchmark(argv[2]);
    }
    lapedit07::LaplacianEditingApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
  }
}
