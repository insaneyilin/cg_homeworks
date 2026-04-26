#include "dense_solve.hpp"

#include <algorithm>
#include <cmath>

namespace imagewarp {

namespace {

constexpr double kEps = 1e-12;

inline double& mat(std::vector<double>& A, int n, int i, int j) {
  return A[static_cast<std::size_t>(i) * static_cast<std::size_t>(n) +
           static_cast<std::size_t>(j)];
}

inline const double& cmat(const std::vector<double>& A, int n, int i, int j) {
  return A[static_cast<std::size_t>(i) * static_cast<std::size_t>(n) +
           static_cast<std::size_t>(j)];
}

}  // namespace

bool solve_dense_linear_system(std::vector<double>& A, std::vector<double>& b,
                               int n) {
  if (n <= 0) {
    return true;
  }

  for (int k = 0; k < n; ++k) {
    int pivot = k;
    double best = std::fabs(cmat(A, n, k, k));
    for (int r = k + 1; r < n; ++r) {
      const double v = std::fabs(cmat(A, n, r, k));
      if (v > best) {
        best = v;
        pivot = r;
      }
    }
    if (best < kEps) {
      return false;
    }
    if (pivot != k) {
      for (int j = 0; j < n; ++j) {
        std::swap(mat(A, n, k, j), mat(A, n, pivot, j));
      }
      std::swap(b[static_cast<std::size_t>(k)],
                b[static_cast<std::size_t>(pivot)]);
    }
    const double akk = mat(A, n, k, k);
    for (int i = k + 1; i < n; ++i) {
      const double f = mat(A, n, i, k) / akk;
      mat(A, n, i, k) = 0.0;
      for (int j = k + 1; j < n; ++j) {
        mat(A, n, i, j) -= f * mat(A, n, k, j);
      }
      b[static_cast<std::size_t>(i)] -= f * b[static_cast<std::size_t>(k)];
    }
  }

  for (int i = n - 1; i >= 0; --i) {
    double sum = b[static_cast<std::size_t>(i)];
    for (int j = i + 1; j < n; ++j) {
      sum -= mat(A, n, i, j) * b[static_cast<std::size_t>(j)];
    }
    const double diag = mat(A, n, i, i);
    if (std::fabs(diag) < kEps) {
      return false;
    }
    b[static_cast<std::size_t>(i)] = sum / diag;
  }
  return true;
}

}  // namespace imagewarp
