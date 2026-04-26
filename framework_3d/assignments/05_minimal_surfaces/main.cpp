#include "app/minimal_surface_app.hpp"
#include "core/mesh_io.hpp"
#include "core/minimal_surface_solver.hpp"
#include "core/topology.hpp"

#include <cstdio>
#include <exception>
#include <string>

namespace {

int RunBenchmark(const std::string& obj_path) {
  minimal05::TriangleMesh input;
  std::string error;
  if (!minimal05::LoadObjMesh(obj_path, &input, &error)) {
    std::fprintf(stderr, "Benchmark load failed: %s\n", error.c_str());
    return 1;
  }
  minimal05::MeshTopology topo;
  if (!minimal05::BuildTopology(input, &topo)) {
    std::fprintf(stderr, "Benchmark topology build failed.\n");
    return 1;
  }

  minimal05::SolveOptions options;
  options.max_iterations = 1200;
  options.tolerance = 1.0e-5F;

  for (minimal05::SolveMethod method :
       {minimal05::SolveMethod::kLocalIterative, minimal05::SolveMethod::kGlobalHarmonic}) {
    minimal05::TriangleMesh solved;
    minimal05::SolveStats stats;
    if (!minimal05::SolveMinimalSurface(input, topo, method, options, &solved, &stats,
                                        &error)) {
      std::fprintf(stderr, "Benchmark solve failed: %s\n", error.c_str());
      return 1;
    }
    const char* method_name = (method == minimal05::SolveMethod::kLocalIterative)
                                  ? "local_iterative"
                                  : "global_harmonic";
    std::printf("method=%s elapsed_ms=%.6f iterations=%d max_disp=%.9e converged=%s\n",
                method_name, stats.elapsed_ms, stats.iterations, stats.max_displacement,
                stats.converged ? "true" : "false");
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc >= 3 && std::string(argv[1]) == "--benchmark") {
      return RunBenchmark(argv[2]);
    }
    minimal05::MinimalSurfaceApp app;
    return app.run();
  } catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
  }
}
