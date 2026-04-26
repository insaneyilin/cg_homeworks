#pragma once

#include "mesh_types.hpp"

#include <string>

namespace minimal05 {

// Load a triangulated OBJ mesh. Supports face tokens in forms: v, v/vt, v//vn, v/vt/vn.
bool LoadObjMesh(const std::string& path, TriangleMesh* out_mesh, std::string* out_error);

}  // namespace minimal05
