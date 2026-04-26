#include "rbf_warper.hpp"

#include <cmath>

#include "dense_solve.hpp"

namespace imagewarp {

namespace {

constexpr double kLogEps = 1e-18;

}  // namespace

double RbfWarper::phi_tps(double r_sq) {
  if (r_sq <= kLogEps) {
    return 0.0;
  }
  const double r2 = r_sq;
  return r2 * std::log(r2);
}

void RbfWarper::solve_component(const std::vector<double>& rhs,
                                std::vector<double>& coeff_out) {
  const int m = n_ + 3;
  std::vector<double> A(
      static_cast<std::size_t>(m) * static_cast<std::size_t>(m), 0.0);
  coeff_out.assign(static_cast<std::size_t>(m), 0.0);

  for (int i = 0; i < n_; ++i) {
    for (int j = 0; j < n_; ++j) {
      const Vec2& qi = pairs_[static_cast<std::size_t>(i)].dest;
      const Vec2& qj = pairs_[static_cast<std::size_t>(j)].dest;
      const double dx = static_cast<double>(qi.x - qj.x);
      const double dy = static_cast<double>(qi.y - qj.y);
      const double r2 = dx * dx + dy * dy;
      double v = phi_tps(r2);
      if (i == j) {
        v += ridge_;
      }
      A[static_cast<std::size_t>(i) * static_cast<std::size_t>(m) +
        static_cast<std::size_t>(j)] = v;
    }
    A[static_cast<std::size_t>(i) * static_cast<std::size_t>(m) +
      static_cast<std::size_t>(n_ + 0)] = 1.0;
    A[static_cast<std::size_t>(i) * static_cast<std::size_t>(m) +
      static_cast<std::size_t>(n_ + 1)] =
        static_cast<double>(pairs_[static_cast<std::size_t>(i)].dest.x);
    A[static_cast<std::size_t>(i) * static_cast<std::size_t>(m) +
      static_cast<std::size_t>(n_ + 2)] =
        static_cast<double>(pairs_[static_cast<std::size_t>(i)].dest.y);
  }

  for (int j = 0; j < n_; ++j) {
    const Vec2& qj = pairs_[static_cast<std::size_t>(j)].dest;
    A[static_cast<std::size_t>(n_ + 0) * static_cast<std::size_t>(m) +
      static_cast<std::size_t>(j)] = 1.0;
    A[static_cast<std::size_t>(n_ + 1) * static_cast<std::size_t>(m) +
      static_cast<std::size_t>(j)] = static_cast<double>(qj.x);
    A[static_cast<std::size_t>(n_ + 2) * static_cast<std::size_t>(m) +
      static_cast<std::size_t>(j)] = static_cast<double>(qj.y);
  }

  coeff_out = rhs;
  ok_ = solve_dense_linear_system(A, coeff_out, m);
}

void RbfWarper::fit(std::span<const ControlPair> pairs) {
  pairs_.assign(pairs.begin(), pairs.end());
  n_ = static_cast<int>(pairs_.size());
  coeff_x_.clear();
  coeff_y_.clear();
  ok_ = false;
  if (n_ == 0) {
    return;
  }
  if (n_ == 1) {
    coeff_x_.resize(1);
    coeff_y_.resize(1);
    return;
  }

  std::vector<double> rhs_x(static_cast<std::size_t>(n_ + 3), 0.0);
  std::vector<double> rhs_y(static_cast<std::size_t>(n_ + 3), 0.0);
  for (int i = 0; i < n_; ++i) {
    rhs_x[static_cast<std::size_t>(i)] =
        static_cast<double>(pairs_[static_cast<std::size_t>(i)].source.x);
    rhs_y[static_cast<std::size_t>(i)] =
        static_cast<double>(pairs_[static_cast<std::size_t>(i)].source.y);
  }

  solve_component(rhs_x, coeff_x_);
  if (!ok_) {
    return;
  }
  solve_component(rhs_y, coeff_y_);
}

Vec2 RbfWarper::backward(const Vec2& dst) const {
  const int n = static_cast<int>(pairs_.size());
  if (n == 0) {
    return dst;
  }
  if (n == 1) {
    const Vec2& p = pairs_[0].source;
    const Vec2& q = pairs_[0].dest;
    return dst + (p - q);
  }
  if (!ok_ || coeff_x_.size() != static_cast<std::size_t>(n + 3) ||
      coeff_y_.size() != static_cast<std::size_t>(n + 3)) {
    return dst;
  }

  double sx = 0.0;
  double sy = 0.0;
  for (int j = 0; j < n; ++j) {
    const Vec2& qj = pairs_[static_cast<std::size_t>(j)].dest;
    const double dx = static_cast<double>(dst.x - qj.x);
    const double dy = static_cast<double>(dst.y - qj.y);
    const double r2 = dx * dx + dy * dy;
    const double b = phi_tps(r2);
    sx += coeff_x_[static_cast<std::size_t>(j)] * b;
    sy += coeff_y_[static_cast<std::size_t>(j)] * b;
  }
  sx += coeff_x_[static_cast<std::size_t>(n + 0)] +
        coeff_x_[static_cast<std::size_t>(n + 1)] * static_cast<double>(dst.x) +
        coeff_x_[static_cast<std::size_t>(n + 2)] * static_cast<double>(dst.y);
  sy += coeff_y_[static_cast<std::size_t>(n + 0)] +
        coeff_y_[static_cast<std::size_t>(n + 1)] * static_cast<double>(dst.x) +
        coeff_y_[static_cast<std::size_t>(n + 2)] * static_cast<double>(dst.y);

  return {static_cast<float>(sx), static_cast<float>(sy)};
}

}  // namespace imagewarp
