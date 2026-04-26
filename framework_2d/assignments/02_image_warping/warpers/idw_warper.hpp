#pragma once

#include "warper.hpp"

namespace imagewarp {

class IdwWarper final : public IWarper {
 public:
  void fit(std::span<const ControlPair> pairs) override;
  Vec2 backward(const Vec2& dst) const override;
  const char* name() const override { return "IDW"; }

  void set_power(float p) { power_ = p; }
  void set_epsilon(float e) { epsilon_ = e; }
  float power() const { return power_; }
  float epsilon() const { return epsilon_; }

 private:
  std::vector<ControlPair> pairs_;
  float power_ = 2.0F;
  float epsilon_ = 1e-5F;
};

}  // namespace imagewarp
