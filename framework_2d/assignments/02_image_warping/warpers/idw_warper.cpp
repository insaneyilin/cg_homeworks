#include "idw_warper.hpp"

#include <cmath>

namespace imagewarp {

void IdwWarper::fit(std::span<const ControlPair> pairs) {
  pairs_.assign(pairs.begin(), pairs.end());
}

Vec2 IdwWarper::backward(const Vec2& dst) const {
  const int n = static_cast<int>(pairs_.size());
  if (n == 0) {
    return dst;
  }
  if (n == 1) {
    const Vec2& p = pairs_[0].source;
    const Vec2& q = pairs_[0].dest;
    return dst + (p - q);
  }

  double wsum = 0.0;
  double sx = 0.0;
  double sy = 0.0;
  for (const ControlPair& cp : pairs_) {
    const float d2 = dist_sq(dst, cp.dest) + epsilon_;
    const double w =
        std::pow(static_cast<double>(d2), -static_cast<double>(power_) * 0.5);
    wsum += w;
    sx += w * static_cast<double>(cp.source.x);
    sy += w * static_cast<double>(cp.source.y);
  }
  if (wsum < 1e-30) {
    return pairs_[0].source;
  }
  return {static_cast<float>(sx / wsum), static_cast<float>(sy / wsum)};
}

}  // namespace imagewarp
