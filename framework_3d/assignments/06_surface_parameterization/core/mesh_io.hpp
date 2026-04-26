#pragma once

#include "mesh_types.hpp"

#include <string>

namespace param06 {

bool LoadObjMesh(const std::string& path, TriangleMesh* out_mesh, std::string* out_error);

}  // namespace param06
