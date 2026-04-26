#include "minimal_surface_solver.hpp"

#include <Eigen/Sparse>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

namespace minimal05 {
namespace {

using Clock = std::chrono::steady_clock;
using Sparse = Eigen::SparseMatrix<double>;
using Triplet = Eigen::Triplet<double>;
using Vec = Eigen::VectorXd;

double SolveLocal(const MeshTopology& topo, const SolveOptions& options,
                  std::vector<glm::vec3>* positions, int* out_iters, bool* out_converged) {
  const int n = static_cast<int>(positions->size());
  std::vector<glm::vec3> next = *positions;

  double last_disp = 0.0;
  bool converged = false;
  int iters = 0;
  for (int iter = 0; iter < options.max_iterations; ++iter) {
    double max_disp = 0.0;
    for (int vi : topo.interior_vertices) {
      const auto& nbr = topo.neighbors[static_cast<std::size_t>(vi)];
      if (nbr.empty()) {
        continue;
      }
      glm::vec3 avg(0.0F);
      for (int vj : nbr) {
        avg += (*positions)[static_cast<std::size_t>(vj)];
      }
      avg /= static_cast<float>(nbr.size());
      next[static_cast<std::size_t>(vi)] = avg;
      const double disp =
          static_cast<double>(glm::length(avg - (*positions)[static_cast<std::size_t>(vi)]));
      max_disp = std::max(max_disp, disp);
    }
    for (int vi : topo.interior_vertices) {
      (*positions)[static_cast<std::size_t>(vi)] = next[static_cast<std::size_t>(vi)];
    }
    iters = iter + 1;
    last_disp = max_disp;
    if (max_disp < static_cast<double>(options.tolerance)) {
      converged = true;
      break;
    }
  }

  *out_iters = iters;
  *out_converged = converged;
  return last_disp;
}

bool SolveGlobal(const MeshTopology& topo, std::vector<glm::vec3>* positions, int* out_iters,
                 bool* out_converged, double* out_disp, std::string* out_error) {
  const int n = static_cast<int>(positions->size());
  const int m = static_cast<int>(topo.interior_vertices.size());
  if (m == 0) {
    *out_iters = 1;
    *out_converged = true;
    *out_disp = 0.0;
    return true;
  }

  std::vector<int> unknown_index(static_cast<std::size_t>(n), -1);
  for (int i = 0; i < m; ++i) {
    unknown_index[static_cast<std::size_t>(topo.interior_vertices[i])] = i;
  }

  std::vector<Triplet> triplets;
  triplets.reserve(static_cast<std::size_t>(m) * 8U);
  Vec bx = Vec::Zero(m);
  Vec by = Vec::Zero(m);
  Vec bz = Vec::Zero(m);

  for (int row = 0; row < m; ++row) {
    const int vi = topo.interior_vertices[row];
    const auto& nbr = topo.neighbors[static_cast<std::size_t>(vi)];
    if (nbr.empty()) {
      triplets.emplace_back(row, row, 1.0);
      continue;
    }
    triplets.emplace_back(row, row, static_cast<double>(nbr.size()));
    for (int vj : nbr) {
      const int col = unknown_index[static_cast<std::size_t>(vj)];
      if (col >= 0) {
        triplets.emplace_back(row, col, -1.0);
      } else {
        const glm::vec3 pj = (*positions)[static_cast<std::size_t>(vj)];
        bx[row] += static_cast<double>(pj.x);
        by[row] += static_cast<double>(pj.y);
        bz[row] += static_cast<double>(pj.z);
      }
    }
  }
  Sparse a(m, m);
  a.setFromTriplets(triplets.begin(), triplets.end());

  Eigen::SparseLU<Sparse> lu;
  lu.analyzePattern(a);
  lu.factorize(a);
  if (lu.info() != Eigen::Success) {
    if (out_error != nullptr) {
      *out_error = "Global solve factorization failed.";
    }
    return false;
  }

  const Vec x = lu.solve(bx);
  const Vec y = lu.solve(by);
  const Vec z = lu.solve(bz);
  if (lu.info() != Eigen::Success) {
    if (out_error != nullptr) {
      *out_error = "Global solve back-substitution failed.";
    }
    return false;
  }

  double max_disp = 0.0;
  for (int i = 0; i < m; ++i) {
    if (!std::isfinite(x[i]) || !std::isfinite(y[i]) || !std::isfinite(z[i])) {
      if (out_error != nullptr) {
        *out_error = "Global solve produced non-finite vertex coordinates.";
      }
      return false;
    }
    const int vi = topo.interior_vertices[i];
    const glm::vec3 before = (*positions)[static_cast<std::size_t>(vi)];
    const glm::vec3 after(static_cast<float>(x[i]), static_cast<float>(y[i]),
                          static_cast<float>(z[i]));
    (*positions)[static_cast<std::size_t>(vi)] = after;
    max_disp = std::max(max_disp, static_cast<double>(glm::length(after - before)));
  }

  *out_iters = 1;
  *out_converged = true;
  *out_disp = max_disp;
  return true;
}

}  // namespace

bool SolveMinimalSurface(const TriangleMesh& input, const MeshTopology& topo,
                         SolveMethod method, const SolveOptions& options,
                         TriangleMesh* out_mesh, SolveStats* out_stats,
                         std::string* out_error) {
  if (out_mesh == nullptr || out_stats == nullptr) {
    if (out_error != nullptr) {
      *out_error = "Output pointers are null.";
    }
    return false;
  }
  if (input.empty()) {
    if (out_error != nullptr) {
      *out_error = "Input mesh is empty.";
    }
    return false;
  }
  if (topo.boundary_vertices.empty()) {
    if (out_error != nullptr) {
      *out_error =
          "No boundary vertices detected. Minimal surface solve requires fixed boundary.";
    }
    return false;
  }

  TriangleMesh mesh = input;
  SolveStats stats;
  stats.method = method;

  const auto t0 = Clock::now();
  if (method == SolveMethod::kLocalIterative) {
    stats.note = "Uniform Laplacian Jacobi iterations.";
    stats.max_displacement =
        SolveLocal(topo, options, &mesh.positions, &stats.iterations, &stats.converged);
  } else {
    stats.note = "Global harmonic solve with fixed boundary.";
    if (!SolveGlobal(topo, &mesh.positions, &stats.iterations, &stats.converged,
                     &stats.max_displacement, out_error)) {
      return false;
    }
  }
  const auto t1 = Clock::now();
  stats.elapsed_ms =
      std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t1 - t0).count();

  *out_mesh = std::move(mesh);
  *out_stats = stats;
  if (out_error != nullptr) {
    out_error->clear();
  }
  return true;
}

}  // namespace minimal05
