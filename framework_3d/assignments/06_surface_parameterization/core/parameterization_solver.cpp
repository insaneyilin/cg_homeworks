#include "parameterization_solver.hpp"

#include <Eigen/Dense>
#include <Eigen/Sparse>
#include <Eigen/SparseLU>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <numeric>
#include <unordered_map>
#include <utility>
#include <vector>

namespace param06 {
namespace {

using Clock = std::chrono::steady_clock;
using Sparse = Eigen::SparseMatrix<double>;
using Triplet = Eigen::Triplet<double>;
using Vec = Eigen::VectorXd;
using Vec2 = Eigen::Vector2d;
using Mat2 = Eigen::Matrix2d;

constexpr double kEps = 1.0e-12;

bool IsFiniteVec2(const glm::vec2& uv) {
  return std::isfinite(static_cast<double>(uv.x)) && std::isfinite(static_cast<double>(uv.y));
}

std::vector<glm::vec2> MapBoundaryLoopToShape(const TriangleMesh& mesh, const MeshTopology& topo,
                                              BoundaryShape shape) {
  std::vector<glm::vec2> uv(mesh.positions.size(), glm::vec2(0.0F));
  const std::vector<int>& loop = topo.boundary_loop;
  const int m = static_cast<int>(loop.size());
  if (m < 3) {
    return uv;
  }
  std::vector<double> prefix(static_cast<std::size_t>(m + 1), 0.0);
  for (int i = 0; i < m; ++i) {
    const glm::vec3 a = mesh.positions[static_cast<std::size_t>(loop[i])];
    const glm::vec3 b = mesh.positions[static_cast<std::size_t>(loop[(i + 1) % m])];
    prefix[static_cast<std::size_t>(i + 1)] =
        prefix[static_cast<std::size_t>(i)] + static_cast<double>(glm::length(b - a));
  }
  const double perimeter = std::max(prefix.back(), kEps);
  for (int i = 0; i < m; ++i) {
    const double t = prefix[static_cast<std::size_t>(i)] / perimeter;
    glm::vec2 p(0.0F);
    if (shape == BoundaryShape::kCircle) {
      const double ang = t * 2.0 * M_PI;
      p = glm::vec2(static_cast<float>(std::cos(ang)), static_cast<float>(std::sin(ang)));
    } else {
      const double s = t * 4.0;
      if (s < 1.0) {
        p = glm::vec2(static_cast<float>(s), 0.0F);
      } else if (s < 2.0) {
        p = glm::vec2(1.0F, static_cast<float>(s - 1.0));
      } else if (s < 3.0) {
        p = glm::vec2(static_cast<float>(3.0 - s), 1.0F);
      } else {
        p = glm::vec2(0.0F, static_cast<float>(4.0 - s));
      }
      p = p * 2.0F - glm::vec2(1.0F);
    }
    uv[static_cast<std::size_t>(loop[i])] = p;
  }
  return uv;
}

double CotangentWeight(const MeshTopology& topo, int vi, int vj) {
  const auto it = topo.edge_cotan_sum.find(EncodeEdge(vi, vj));
  if (it == topo.edge_cotan_sum.end()) {
    return 0.0;
  }
  return std::max(1.0e-8, 0.5 * it->second);
}

double UniformWeight(int /*vi*/, int /*vj*/) { return 1.0; }

double MvcWeightForNeighbor(const TriangleMesh& mesh, const MeshTopology& topo, int vi, int vj) {
  const auto& nbr = topo.neighbors[static_cast<std::size_t>(vi)];
  if (nbr.size() < 2) {
    return 1.0;
  }
  const glm::vec3 p = mesh.positions[static_cast<std::size_t>(vi)];
  glm::vec3 n(0.0F);
  for (int fi : topo.vertex_faces[static_cast<std::size_t>(vi)]) {
    const std::size_t base = static_cast<std::size_t>(fi) * 3U;
    const glm::vec3& a = mesh.positions[mesh.indices[base]];
    const glm::vec3& b = mesh.positions[mesh.indices[base + 1U]];
    const glm::vec3& c = mesh.positions[mesh.indices[base + 2U]];
    n += glm::cross(b - a, c - a);
  }
  if (glm::length(n) < 1.0e-8F) {
    n = glm::vec3(0.0F, 0.0F, 1.0F);
  } else {
    n = glm::normalize(n);
  }
  glm::vec3 t = glm::cross(n, glm::vec3(1.0F, 0.0F, 0.0F));
  if (glm::length(t) < 1.0e-8F) {
    t = glm::cross(n, glm::vec3(0.0F, 1.0F, 0.0F));
  }
  t = glm::normalize(t);
  const glm::vec3 bvec = glm::normalize(glm::cross(n, t));

  struct DirItem {
    int v = -1;
    glm::vec2 d{0.0F};
    double angle = 0.0;
  };
  std::vector<DirItem> items;
  items.reserve(nbr.size());
  for (int nk : nbr) {
    glm::vec3 dir3 = mesh.positions[static_cast<std::size_t>(nk)] - p;
    dir3 -= n * glm::dot(dir3, n);
    const double len = static_cast<double>(glm::length(dir3));
    if (len < 1.0e-12) {
      continue;
    }
    const glm::vec2 d(static_cast<float>(glm::dot(dir3, t) / static_cast<float>(len)),
                      static_cast<float>(glm::dot(dir3, bvec) / static_cast<float>(len)));
    items.push_back({nk, d, std::atan2(static_cast<double>(d.y), static_cast<double>(d.x))});
  }
  if (items.size() < 2) {
    return 1.0;
  }
  std::sort(items.begin(), items.end(), [](const DirItem& a, const DirItem& b) {
    return a.angle < b.angle;
  });
  int idx = -1;
  for (int k = 0; k < static_cast<int>(items.size()); ++k) {
    if (items[static_cast<std::size_t>(k)].v == vj) {
      idx = k;
      break;
    }
  }
  if (idx < 0) {
    return 1.0;
  }
  const int k_prev = (idx - 1 + static_cast<int>(items.size())) % static_cast<int>(items.size());
  const int k_next = (idx + 1) % static_cast<int>(items.size());
  const auto angle_between = [](const glm::vec2& a, const glm::vec2& b) {
    double dot_ab = static_cast<double>(glm::dot(a, b));
    dot_ab = std::clamp(dot_ab, -1.0, 1.0);
    return std::acos(dot_ab);
  };
  const double alpha_prev =
      angle_between(items[static_cast<std::size_t>(k_prev)].d, items[static_cast<std::size_t>(idx)].d);
  const double alpha_next =
      angle_between(items[static_cast<std::size_t>(idx)].d, items[static_cast<std::size_t>(k_next)].d);
  const double dist = std::max(
      1.0e-8, static_cast<double>(glm::length(mesh.positions[static_cast<std::size_t>(vj)] - p)));
  const double w = (std::tan(alpha_prev * 0.5) + std::tan(alpha_next * 0.5)) / dist;
  return std::max(w, 1.0e-8);
}

using WeightFunc = double (*)(int, int);

bool SolveFixedBoundary(const TriangleMesh& input, const MeshTopology& topo,
                        ParameterizationMethod method, BoundaryShape shape,
                        std::vector<glm::vec2>* out_uv, std::string* out_error) {
  if (topo.boundary_loop.size() < 3) {
    if (out_error != nullptr) {
      *out_error = "Boundary loop is invalid.";
    }
    return false;
  }
  std::vector<glm::vec2> uv = MapBoundaryLoopToShape(input, topo, shape);
  const int n = static_cast<int>(input.positions.size());
  std::vector<int> unknown_index(static_cast<std::size_t>(n), -1);
  const int m = static_cast<int>(topo.interior_vertices.size());
  for (int i = 0; i < m; ++i) {
    unknown_index[static_cast<std::size_t>(topo.interior_vertices[i])] = i;
  }
  if (m == 0) {
    *out_uv = std::move(uv);
    return true;
  }

  std::vector<Triplet> triplets;
  Vec bx = Vec::Zero(m);
  Vec by = Vec::Zero(m);
  triplets.reserve(static_cast<std::size_t>(m) * 10U);

  for (int row = 0; row < m; ++row) {
    const int vi = topo.interior_vertices[row];
    const auto& nbr = topo.neighbors[static_cast<std::size_t>(vi)];
    if (nbr.empty()) {
      triplets.emplace_back(row, row, 1.0);
      continue;
    }
    std::vector<double> wij(nbr.size(), 1.0);
    double sumw = 0.0;
    for (std::size_t k = 0; k < nbr.size(); ++k) {
      const int vj = nbr[k];
      double w = 1.0;
      if (method == ParameterizationMethod::kUniformFloater) {
        w = UniformWeight(vi, vj);
      } else if (method == ParameterizationMethod::kCotangentFloater ||
                 method == ParameterizationMethod::kArap) {
        w = CotangentWeight(topo, vi, vj);
      } else if (method == ParameterizationMethod::kMvcFloater) {
        w = MvcWeightForNeighbor(input, topo, vi, vj);
      }
      wij[k] = std::max(w, 1.0e-8);
      sumw += wij[k];
    }
    if (sumw < kEps) {
      triplets.emplace_back(row, row, 1.0);
      continue;
    }
    triplets.emplace_back(row, row, 1.0);
    for (std::size_t k = 0; k < nbr.size(); ++k) {
      const int vj = nbr[k];
      const double wn = wij[k] / sumw;
      const int col = unknown_index[static_cast<std::size_t>(vj)];
      if (col >= 0) {
        triplets.emplace_back(row, col, -wn);
      } else {
        bx[row] += wn * static_cast<double>(uv[static_cast<std::size_t>(vj)].x);
        by[row] += wn * static_cast<double>(uv[static_cast<std::size_t>(vj)].y);
      }
    }
  }

  Sparse A(m, m);
  A.setFromTriplets(triplets.begin(), triplets.end());
  Eigen::SparseLU<Sparse> lu;
  lu.analyzePattern(A);
  lu.factorize(A);
  if (lu.info() != Eigen::Success) {
    if (out_error != nullptr) {
      *out_error = "Fixed-boundary solve factorization failed.";
    }
    return false;
  }
  const Vec x = lu.solve(bx);
  const Vec y = lu.solve(by);
  if (lu.info() != Eigen::Success) {
    if (out_error != nullptr) {
      *out_error = "Fixed-boundary solve failed.";
    }
    return false;
  }
  for (int i = 0; i < m; ++i) {
    const int vi = topo.interior_vertices[i];
    uv[static_cast<std::size_t>(vi)] =
        glm::vec2(static_cast<float>(x[i]), static_cast<float>(y[i]));
    if (!IsFiniteVec2(uv[static_cast<std::size_t>(vi)])) {
      if (out_error != nullptr) {
        *out_error = "Fixed-boundary solve produced non-finite UV values.";
      }
      return false;
    }
  }
  *out_uv = std::move(uv);
  return true;
}

double ComputeArapEnergy(const MeshTopology& topo, const std::vector<glm::vec2>& uv,
                         const std::vector<glm::vec2>& ref2d, const std::vector<Mat2>& rotations) {
  double energy = 0.0;
  for (std::size_t vi = 0; vi < topo.neighbors.size(); ++vi) {
    for (int vj : topo.neighbors[vi]) {
      if (static_cast<int>(vi) >= vj) {
        continue;
      }
      const double w = std::max(1.0e-8, CotangentWeight(topo, static_cast<int>(vi), vj));
      const Vec2 du(static_cast<double>(uv[vi].x - uv[static_cast<std::size_t>(vj)].x),
                    static_cast<double>(uv[vi].y - uv[static_cast<std::size_t>(vj)].y));
      const Vec2 dq(static_cast<double>(ref2d[vi].x - ref2d[static_cast<std::size_t>(vj)].x),
                    static_cast<double>(ref2d[vi].y - ref2d[static_cast<std::size_t>(vj)].y));
      const Vec2 rij = 0.5 * (rotations[vi] + rotations[static_cast<std::size_t>(vj)]) * dq;
      const Vec2 diff = du - rij;
      energy += w * diff.squaredNorm();
    }
  }
  return energy;
}

bool SolveArap(const TriangleMesh& input, const MeshTopology& topo, const SolveOptions& options,
               std::vector<glm::vec2>* out_uv, SolveStats* stats, std::string* out_error) {
  std::vector<glm::vec2> ref2d;
  if (!SolveFixedBoundary(input, topo, ParameterizationMethod::kCotangentFloater,
                          options.boundary_shape, &ref2d, out_error)) {
    return false;
  }
  std::vector<glm::vec2> uv = ref2d;
  const int n = static_cast<int>(input.positions.size());
  if (n < 3) {
    if (out_error != nullptr) {
      *out_error = "Mesh has too few vertices for ARAP.";
    }
    return false;
  }

  int anchor0 = 0;
  int anchor1 = 1;
  double best_dist = -1.0;
  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      const glm::vec2 d = ref2d[static_cast<std::size_t>(j)] - ref2d[static_cast<std::size_t>(i)];
      const double dist = static_cast<double>(glm::dot(d, d));
      if (dist > best_dist) {
        best_dist = dist;
        anchor0 = i;
        anchor1 = j;
      }
    }
  }

  std::vector<int> free_vertices;
  free_vertices.reserve(static_cast<std::size_t>(n - 2));
  std::vector<int> free_index(static_cast<std::size_t>(n), -1);
  for (int i = 0; i < n; ++i) {
    if (i == anchor0 || i == anchor1) {
      continue;
    }
    free_index[static_cast<std::size_t>(i)] = static_cast<int>(free_vertices.size());
    free_vertices.push_back(i);
  }
  const int m = static_cast<int>(free_vertices.size());
  std::vector<Mat2> rotations(static_cast<std::size_t>(n), Mat2::Identity());

  stats->iterations = 0;
  stats->converged = false;
  stats->initial_energy = 0.0;
  stats->final_energy = 0.0;

  for (int iter = 0; iter < options.max_iterations; ++iter) {
    for (int vi = 0; vi < n; ++vi) {
      Mat2 cov = Mat2::Zero();
      for (int vj : topo.neighbors[static_cast<std::size_t>(vi)]) {
        const double w = std::max(1.0e-8, CotangentWeight(topo, vi, vj));
        const Vec2 pu(static_cast<double>(uv[static_cast<std::size_t>(vi)].x -
                                          uv[static_cast<std::size_t>(vj)].x),
                      static_cast<double>(uv[static_cast<std::size_t>(vi)].y -
                                          uv[static_cast<std::size_t>(vj)].y));
        const Vec2 pq(static_cast<double>(ref2d[static_cast<std::size_t>(vi)].x -
                                          ref2d[static_cast<std::size_t>(vj)].x),
                      static_cast<double>(ref2d[static_cast<std::size_t>(vi)].y -
                                          ref2d[static_cast<std::size_t>(vj)].y));
        cov += w * pu * pq.transpose();
      }
      Eigen::JacobiSVD<Mat2> svd(cov, Eigen::ComputeFullU | Eigen::ComputeFullV);
      Mat2 U = svd.matrixU();
      Mat2 V = svd.matrixV();
      Mat2 R = U * V.transpose();
      if (R.determinant() < 0.0) {
        U.col(1) *= -1.0;
        R = U * V.transpose();
      }
      rotations[static_cast<std::size_t>(vi)] = R;
    }

    std::vector<Triplet> triplets;
    Vec bx = Vec::Zero(m);
    Vec by = Vec::Zero(m);
    triplets.reserve(static_cast<std::size_t>(m) * 10U);
    for (int row = 0; row < m; ++row) {
      const int vi = free_vertices[static_cast<std::size_t>(row)];
      const auto& nbr = topo.neighbors[static_cast<std::size_t>(vi)];
      double diag = 0.0;
      Vec2 rhs = Vec2::Zero();
      for (int vj : nbr) {
        const double w = std::max(1.0e-8, CotangentWeight(topo, vi, vj));
        diag += w;
        const Vec2 pq(static_cast<double>(ref2d[static_cast<std::size_t>(vi)].x -
                                          ref2d[static_cast<std::size_t>(vj)].x),
                      static_cast<double>(ref2d[static_cast<std::size_t>(vi)].y -
                                          ref2d[static_cast<std::size_t>(vj)].y));
        rhs += 0.5 * w *
               (rotations[static_cast<std::size_t>(vi)] + rotations[static_cast<std::size_t>(vj)]) *
               pq;
        const int col = free_index[static_cast<std::size_t>(vj)];
        if (col >= 0) {
          triplets.emplace_back(row, col, -w);
        } else {
          rhs[0] += w * static_cast<double>(uv[static_cast<std::size_t>(vj)].x);
          rhs[1] += w * static_cast<double>(uv[static_cast<std::size_t>(vj)].y);
        }
      }
      triplets.emplace_back(row, row, std::max(diag, 1.0e-8));
      bx[row] = rhs[0];
      by[row] = rhs[1];
    }
    Sparse A(m, m);
    A.setFromTriplets(triplets.begin(), triplets.end());
    Eigen::SparseLU<Sparse> lu;
    lu.analyzePattern(A);
    lu.factorize(A);
    if (lu.info() != Eigen::Success) {
      if (out_error != nullptr) {
        *out_error = "ARAP factorization failed.";
      }
      return false;
    }
    const Vec x = lu.solve(bx);
    const Vec y = lu.solve(by);
    if (lu.info() != Eigen::Success) {
      if (out_error != nullptr) {
        *out_error = "ARAP linear solve failed.";
      }
      return false;
    }
    double max_delta = 0.0;
    for (int i = 0; i < m; ++i) {
      const int vi = free_vertices[static_cast<std::size_t>(i)];
      const glm::vec2 before = uv[static_cast<std::size_t>(vi)];
      uv[static_cast<std::size_t>(vi)] =
          glm::vec2(static_cast<float>(x[i]), static_cast<float>(y[i]));
      if (!IsFiniteVec2(uv[static_cast<std::size_t>(vi)])) {
        if (out_error != nullptr) {
          *out_error = "ARAP produced non-finite UV values.";
        }
        return false;
      }
      const glm::vec2 d = uv[static_cast<std::size_t>(vi)] - before;
      max_delta = std::max(max_delta, static_cast<double>(glm::length(d)));
    }
    stats->iterations = iter + 1;
    const double energy = ComputeArapEnergy(topo, uv, ref2d, rotations);
    if (iter == 0) {
      stats->initial_energy = energy;
    }
    stats->final_energy = energy;
    if (max_delta < static_cast<double>(options.tolerance)) {
      stats->converged = true;
      break;
    }
  }
  if (stats->iterations == 0) {
    stats->iterations = 1;
    stats->converged = true;
  }
  *out_uv = std::move(uv);
  return true;
}

double ComputeDirichletEnergy(const MeshTopology& topo, const std::vector<glm::vec2>& uv) {
  double energy = 0.0;
  for (std::size_t i = 0; i < topo.neighbors.size(); ++i) {
    for (int j : topo.neighbors[i]) {
      if (static_cast<int>(i) >= j) {
        continue;
      }
      const glm::vec2 d = uv[i] - uv[static_cast<std::size_t>(j)];
      energy += static_cast<double>(glm::dot(d, d));
    }
  }
  return energy;
}

void NormalizeUvToUnitBox(std::vector<glm::vec2>* uv) {
  if (uv->empty()) {
    return;
  }
  glm::vec2 min_uv = (*uv)[0];
  glm::vec2 max_uv = (*uv)[0];
  for (const glm::vec2& p : *uv) {
    min_uv = glm::min(min_uv, p);
    max_uv = glm::max(max_uv, p);
  }
  const glm::vec2 ext = max_uv - min_uv;
  const float sx = (ext.x > 1.0e-8F) ? (1.0F / ext.x) : 1.0F;
  const float sy = (ext.y > 1.0e-8F) ? (1.0F / ext.y) : 1.0F;
  for (glm::vec2& p : *uv) {
    p = glm::vec2((p.x - min_uv.x) * sx, (p.y - min_uv.y) * sy);
  }
}

}  // namespace

bool SolveParameterization(const TriangleMesh& input, const MeshTopology& topo,
                           ParameterizationMethod method, const SolveOptions& options,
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
      *out_error = "No boundary vertices detected.";
    }
    return false;
  }
  SolveStats stats;
  stats.method = method;
  const auto t0 = Clock::now();
  std::vector<glm::vec2> uv;
  bool ok = false;
  if (method == ParameterizationMethod::kArap) {
    stats.note = "ARAP local/global optimization initialized from cotangent Floater.";
    ok = SolveArap(input, topo, options, &uv, &stats, out_error);
  } else {
    if (method == ParameterizationMethod::kUniformFloater) {
      stats.note = "Floater fixed-boundary with uniform weights.";
    } else if (method == ParameterizationMethod::kCotangentFloater) {
      stats.note = "Floater fixed-boundary with cotangent weights.";
    } else {
      stats.note = "Floater fixed-boundary with mean value style weights.";
    }
    ok = SolveFixedBoundary(input, topo, method, options.boundary_shape, &uv, out_error);
    stats.iterations = 1;
    stats.converged = ok;
    if (ok) {
      stats.initial_energy = ComputeDirichletEnergy(topo, uv);
      stats.final_energy = stats.initial_energy;
    }
  }
  const auto t1 = Clock::now();
  stats.elapsed_ms =
      std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(t1 - t0).count();
  if (!ok) {
    return false;
  }
  NormalizeUvToUnitBox(&uv);
  TriangleMesh result = input;
  result.texcoords = std::move(uv);
  *out_mesh = std::move(result);
  *out_stats = stats;
  if (out_error != nullptr) {
    out_error->clear();
  }
  return true;
}

}  // namespace param06
