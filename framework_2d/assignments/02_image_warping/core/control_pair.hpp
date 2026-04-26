#pragma once

#include "vec2.hpp"

namespace imagewarp {

// Source anchor p (where content comes from) and destination handle q (where
// the user places the control in output space). Backward map T satisfies
// T(q) = p.
struct ControlPair {
  Vec2 source{};
  Vec2 dest{};
};

}  // namespace imagewarp
