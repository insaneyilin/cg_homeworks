#pragma once

#include "mesh_types.hpp"

#include <vector>

namespace minimal05 {

std::vector<float> BuildInterleavedPosNormal(const TriangleMesh& mesh);

}  // namespace minimal05
