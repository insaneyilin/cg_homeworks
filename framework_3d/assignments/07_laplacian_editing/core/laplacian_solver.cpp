#include "laplacian_solver.hpp"

#include <Eigen/Dense>
#include <Eigen/Sparse>
#include <Eigen/SparseCholesky>

#include <chrono>
#include <cmath>
#include <unordered_set>
#include <vector>

namespace lapedit07 {
namespace {

using Clock = std::chrono::steady_clock;
using Sparse = Eigen::SparseMatrix<double>;
using Triplet = Eigen::Triplet<double>;
using Vec = Eigen::VectorXd;
using Vec3 = Eigen::Vector3d;
using Mat3 = Eigen::Matrix3d;

bool IsFinite3(const glm::vec3& p) {
  return std::isfinite(static_cast<double>(p.x)) && std::isfinite(static_cast<double>(p.y)) &&
         std::isfinite(static_cast<double>(p.z));
}

double EdgeWeight(const MeshTopology& topo, int vi, int vj, LaplacianWeightMode mode) {
  if (mode == LaplacianWeightMode::kUniform) {
    return 1.0;
  }
  return CotangentWeight(topo, vi, vj);
}

bool BuildLaplacian(const MeshTopology& topo, LaplacianWeightMode mode, Sparse* out_l) {
  if (out_l == nullptr) {
    return false;
  }
  const int n = static_cast<int>(topo.neighbors.size());
  std::vector<Triplet> t;
  t.reserve(static_cast<std::size_t>(n) * 12U);
  for (int i = 0; i < n; ++i) {
    const auto& nbr = topo.neighbors[static_cast<std::size_t>(i)];
    if (nbr.empty()) {
      t.emplace_back(i, i, 1.0);
      continue;
    }
    double diag = 0.0;
    for (int j : nbr) {
      const double w = std::max(1.0e-8, EdgeWeight(topo, i, j, mode));
      diag += w;
      t.emplace_back(i, j, -w);
    }
    t.emplace_back(i, i, diag);
  }
  out_l->resize(n, n);
  out_l->setFromTriplets(t.begin(), t.end());
  return true;
}

std::vector<Vec3> ComputeDelta(const Sparse& l, const std::vector<glm::vec3>& x) {
  const int n = static_cast<int>(x.size());
  Vec vx(n), vy(n), vz(n);
  for (int i = 0; i < n; ++i) {
    vx[i] = static_cast<double>(x[static_cast<std::size_t>(i)].x);
    vy[i] = static_cast<double>(x[static_cast<std::size_t>(i)].y);
    vz[i] = static_cast<double>(x[static_cast<std::size_t>(i)].z);
  }
  const Vec dx = l * vx;
  const Vec dy = l * vy;
  const Vec dz = l * vz;
  std::vector<Vec3> delta(static_cast<std::size_t>(n), Vec3::Zero());
  for (int i = 0; i < n; ++i) {
    delta[static_cast<std::size_t>(i)] = Vec3(dx[i], dy[i], dz[i]);
  }
  return delta;
}

std::vector<Mat3> ComputeLocalRotations(const MeshTopology& topo, const std::vector<glm::vec3>& rest,
                                        const std::vector<glm::vec3>& curr,
                                        LaplacianWeightMode mode) {
  const int n = static_cast<int>(rest.size());
  std::vector<Mat3> rotations(static_cast<std::size_t>(n), Mat3::Identity());
  for (int i = 0; i < n; ++i) {
    Mat3 cov = Mat3::Zero();
    for (int j : topo.neighbors[static_cast<std::size_t>(i)]) {
      const double w = std::max(1.0e-8, EdgeWeight(topo, i, j, mode));
      const glm::vec3 er = rest[static_cast<std::size_t>(i)] - rest[static_cast<std::size_t>(j)];
      const glm::vec3 ec = curr[static_cast<std::size_t>(i)] - curr[static_cast<std::size_t>(j)];
      Vec3 a(static_cast<double>(ec.x), static_cast<double>(ec.y), static_cast<double>(ec.z));
      Vec3 b(static_cast<double>(er.x), static_cast<double>(er.y), static_cast<double>(er.z));
      cov += w * a * b.transpose();
    }
    Eigen::JacobiSVD<Mat3> svd(cov, Eigen::ComputeFullU | Eigen::ComputeFullV);
    Mat3 u = svd.matrixU();
    Mat3 v = svd.matrixV();
    Mat3 r = u * v.transpose();
    if (r.determinant() < 0.0) {
      u.col(2) *= -1.0;
      r = u * v.transpose();
    }
    rotations[static_cast<std::size_t>(i)] = r;
  }
  return rotations;
}

bool SolveLinearSystem(const Sparse& l, const std::vector<Vec3>& target_delta,
                       const SelectionState& selection,
                       const std::unordered_map<int, glm::vec3>& handle_targets,
                       const std::vector<glm::vec3>& rest_pos, float constraint_weight,
                       std::vector<glm::vec3>* out_pos, std::string* out_error) {
  const int n = static_cast<int>(rest_pos.size());
  const Sparse lt = l.transpose();
  Sparse a = lt * l;

  std::vector<Triplet> diag_add;
  Vec bx = Vec::Zero(n);
  Vec by = Vec::Zero(n);
  Vec bz = Vec::Zero(n);
  for (int i = 0; i < n; ++i) {
    bx[i] = target_delta[static_cast<std::size_t>(i)][0];
    by[i] = target_delta[static_cast<std::size_t>(i)][1];
    bz[i] = target_delta[static_cast<std::size_t>(i)][2];
  }
  bx = lt * bx;
  by = lt * by;
  bz = lt * bz;

  const double cw = std::max(1.0, static_cast<double>(constraint_weight));
  for (int v : selection.fixed_vertices) {
    if (v < 0 || v >= n) {
      continue;
    }
    diag_add.emplace_back(v, v, cw);
    const glm::vec3 p = rest_pos[static_cast<std::size_t>(v)];
    bx[v] += cw * static_cast<double>(p.x);
    by[v] += cw * static_cast<double>(p.y);
    bz[v] += cw * static_cast<double>(p.z);
  }
  for (const auto& kv : handle_targets) {
    const int v = kv.first;
    if (v < 0 || v >= n) {
      continue;
    }
    diag_add.emplace_back(v, v, cw);
    bx[v] += cw * static_cast<double>(kv.second.x);
    by[v] += cw * static_cast<double>(kv.second.y);
    bz[v] += cw * static_cast<double>(kv.second.z);
  }
  if (diag_add.empty()) {
    if (out_error != nullptr) {
      *out_error = "No constraints set. Please select fixed/handle vertices.";
    }
    return false;
  }
  Sparse c(n, n);
  c.setFromTriplets(diag_add.begin(), diag_add.end());
  a += c;
  a.makeCompressed();

  Eigen::SimplicialLDLT<Sparse> ldlt;
  ldlt.compute(a);
  if (ldlt.info() != Eigen::Success) {
    if (out_error != nullptr) {
      *out_error = "Factorization failed. Constraints may be degenerate.";
    }
    return false;
  }
  const Vec x = ldlt.solve(bx);
  const Vec y = ldlt.solve(by);
  const Vec z = ldlt.solve(bz);
  if (ldlt.info() != Eigen::Success) {
    if (out_error != nullptr) {
      *out_error = "Linear solve failed.";
    }
    return false;
  }
  out_pos->resize(static_cast<std::size_t>(n));
  for (int i = 0; i < n; ++i) {
    (*out_pos)[static_cast<std::size_t>(i)] =
        glm::vec3(static_cast<float>(x[i]), static_cast<float>(y[i]), static_cast<float>(z[i]));
    if (!IsFinite3((*out_pos)[static_cast<std::size_t>(i)])) {
      if (out_error != nullptr) {
        *out_error = "Solver produced non-finite vertex values.";
      }
      return false;
    }
  }
  return true;
}

}  // namespace

bool SolveLaplacianEditing(const TriangleMesh& rest_mesh, const MeshTopology& topo,
                           const SelectionState& selection,
                           const std::unordered_map<int, glm::vec3>& handle_targets,
                           const SolveOptions& options, TriangleMesh* out_deformed,
                           SolveStats* out_stats, std::string* out_error) {
  if (out_deformed == nullptr || out_stats == nullptr) {
    if (out_error != nullptr) {
      *out_error = "Output pointers are null.";
    }
    return false;
  }
  if (rest_mesh.empty()) {
    if (out_error != nullptr) {
      *out_error = "Mesh is empty.";
    }
    return false;
  }
  if (selection.fixed_vertices.empty()) {
    if (out_error != nullptr) {
      *out_error = "At least one fixed vertex is required.";
    }
    return false;
  }
  if (selection.handle_vertices.empty() || handle_targets.empty()) {
    if (out_error != nullptr) {
      *out_error = "At least one handle vertex is required.";
    }
    return false;
  }

  const auto t0 = Clock::now();
  Sparse l;
  BuildLaplacian(topo, options.weight_mode, &l);
  const std::vector<Vec3> delta_rest = ComputeDelta(l, rest_mesh.positions);

  std::vector<glm::vec3> curr = rest_mesh.positions;
  std::vector<glm::vec3> next = curr;
  SolveStats stats;
  stats.note = options.use_rotation_invariant ? "Rotation-invariant Laplacian editing."
                                              : "Base Laplacian editing.";

  const int max_iter = options.use_rotation_invariant ? std::max(1, options.max_iterations) : 1;
  for (int iter = 0; iter < max_iter; ++iter) {
    std::vector<Vec3> delta_target = delta_rest;
    if (options.use_rotation_invariant) {
      const std::vector<Mat3> rotations =
          ComputeLocalRotations(topo, rest_mesh.positions, curr, options.weight_mode);
      for (std::size_t i = 0; i < delta_target.size(); ++i) {
        delta_target[i] = rotations[i] * delta_rest[i];
      }
    }

    std::string solve_error;
    if (!SolveLinearSystem(l, delta_target, selection, handle_targets, rest_mesh.positions,
                           options.constraint_weight, &next, &solve_error)) {
      if (out_error != nullptr) {
        *out_error = solve_error;
      }
      return false;
    }

    double max_delta = 0.0;
    for (std::size_t i = 0; i < curr.size(); ++i) {
      const glm::vec3 d = next[i] - curr[i];
      max_delta = std::max(max_delta, static_cast<double>(glm::length(d)));
    }
    curr = next;
    stats.iterations = iter + 1;
    stats.max_displacement = max_delta;
    if (max_delta < static_cast<double>(options.tolerance)) {
      stats.converged = true;
      break;
    }
  }
  if (!options.use_rotation_invariant) {
    stats.converged = true;
  }

  TriangleMesh out = rest_mesh;
  out.positions = std::move(curr);
  *out_deformed = std::move(out);
  const auto t1 = Clock::now();
  stats.elapsed_ms =
      std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t1 - t0).count();
  *out_stats = stats;
  if (out_error != nullptr) {
    out_error->clear();
  }
  return true;
}

}  // namespace lapedit07
