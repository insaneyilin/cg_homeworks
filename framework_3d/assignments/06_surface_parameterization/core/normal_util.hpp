#pragma once

#include "mesh_types.hpp"

#include <vector>

namespace param06 {

std::vector<float> BuildInterleavedPosNormalUv(const TriangleMesh& mesh);

}  // namespace param06
