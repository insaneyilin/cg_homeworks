#pragma once

#include <span>
#include <vector>

#include "control_pair.hpp"

namespace imagewarp {

// Maps output (destination) coordinates to source coordinates for inverse
// warping: sample input at backward(dst).
class IWarper {
 public:
  virtual ~IWarper() = default;

  virtual void fit(std::span<const ControlPair> pairs) = 0;

  // T(dst): output-space point -> source-space sample location.
  virtual Vec2 backward(const Vec2& dst) const = 0;

  virtual const char* name() const = 0;
};

}  // namespace imagewarp
