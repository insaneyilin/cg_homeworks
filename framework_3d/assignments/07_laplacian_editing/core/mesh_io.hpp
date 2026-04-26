#pragma once

#include "mesh_types.hpp"

#include <string>

namespace lapedit07 {

bool LoadObjMesh(const std::string& path, TriangleMesh* out_mesh, std::string* out_error);

}  // namespace lapedit07
