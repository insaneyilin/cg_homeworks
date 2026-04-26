#pragma once

#include "mesh_types.hpp"

#include <vector>

namespace lapedit07 {

std::vector<float> BuildInterleavedPosNormal(const TriangleMesh& mesh);

}  // namespace lapedit07
