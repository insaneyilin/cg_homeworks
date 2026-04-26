#pragma once

#include "warper.hpp"

namespace imagewarp {

// Thin-plate spline (TPS) style RBF in 2D: phi(r) = r^2 log(r), with linear
// polynomial tail. Fits T(q_i) = p_i in backward form.
class RbfWarper final : public IWarper {
 public:
  void fit(std::span<const ControlPair> pairs) override;
  Vec2 backward(const Vec2& dst) const override;
  const char* name() const override { return "RBF (TPS)"; }

  void set_ridge(double r) { ridge_ = r; }

 private:
  std::vector<ControlPair> pairs_;
  std::vector<double> coeff_x_;
  std::vector<double> coeff_y_;
  int n_ = 0;
  double ridge_ = 1e-8;
  bool ok_ = false;

  static double phi_tps(double r_sq);
  void solve_component(const std::vector<double>& rhs,
                       std::vector<double>& coeff_out);
};

}  // namespace imagewarp
