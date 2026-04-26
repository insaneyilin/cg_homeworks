#include "app/surface_parameterization_app.hpp"
#include "core/mesh_io.hpp"
#include "core/parameterization_solver.hpp"
#include "core/topology.hpp"

#include <cstdio>
#include <exception>
#include <string>
#include <vector>

namespace {

int RunBenchmark(const std::string& obj_path) {
  param06::TriangleMesh input;
  std::string error;
  if (!param06::LoadObjMesh(obj_path, &input, &error)) {
    std::fprintf(stderr, "Benchmark load failed: %s\n", error.c_str());
    return 1;
  }
  param06::MeshTopology topo;
  if (!param06::BuildTopology(input, &topo, &error)) {
    std::fprintf(stderr, "Benchmark topology build failed: %s\n", error.c_str());
    return 1;
  }
  param06::SolveOptions options;
  options.boundary_shape = param06::BoundaryShape::kCircle;
  options.max_iterations = 30;
  options.tolerance = 1.0e-6F;

  const std::vector<param06::ParameterizationMethod> methods = {
      param06::ParameterizationMethod::kUniformFloater,
      param06::ParameterizationMethod::kCotangentFloater,
      param06::ParameterizationMethod::kMvcFloater,
      param06::ParameterizationMethod::kArap};
  for (param06::ParameterizationMethod method : methods) {
    param06::TriangleMesh solved;
    param06::SolveStats stats;
    if (!param06::SolveParameterization(input, topo, method, options, &solved, &stats, &error)) {
      std::fprintf(stderr, "Benchmark solve failed: %s\n", error.c_str());
      return 1;
    }
    std::printf(
        "method=%d elapsed_ms=%.6f iterations=%d initial_energy=%.9e final_energy=%.9e "
        "converged=%s\n",
        static_cast<int>(method), stats.elapsed_ms, stats.iterations, stats.initial_energy,
        stats.final_energy, stats.converged ? "true" : "false");
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc >= 3 && std::string(argv[1]) == "--benchmark") {
      return RunBenchmark(argv[2]);
    }
    param06::SurfaceParameterizationApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
  }
}
