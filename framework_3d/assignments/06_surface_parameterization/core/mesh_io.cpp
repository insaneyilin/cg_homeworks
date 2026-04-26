#include "mesh_io.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace param06 {
namespace {

int ParseObjVertexIndex(const std::string& token) {
  const std::size_t slash = token.find('/');
  const std::string index_str = (slash == std::string::npos) ? token : token.substr(0, slash);
  if (index_str.empty()) {
    return 0;
  }
  return std::stoi(index_str);
}

}  // namespace

bool LoadObjMesh(const std::string& path, TriangleMesh* out_mesh, std::string* out_error) {
  if (out_mesh == nullptr) {
    if (out_error != nullptr) {
      *out_error = "Output mesh pointer is null.";
    }
    return false;
  }

  std::ifstream in(path);
  if (!in) {
    if (out_error != nullptr) {
      *out_error = "Cannot open OBJ file: " + path;
    }
    return false;
  }

  TriangleMesh mesh;
  std::string line;
  int line_no = 0;
  while (std::getline(in, line)) {
    ++line_no;
    if (line.empty() || line[0] == '#') {
      continue;
    }
    std::istringstream iss(line);
    std::string tag;
    iss >> tag;
    if (tag == "v") {
      glm::vec3 p(0.0F);
      if (!(iss >> p.x >> p.y >> p.z)) {
        if (out_error != nullptr) {
          *out_error = "Failed to parse vertex at line " + std::to_string(line_no);
        }
        return false;
      }
      mesh.positions.push_back(p);
    } else if (tag == "f") {
      std::vector<unsigned int> face;
      std::string tok;
      while (iss >> tok) {
        const int vi = ParseObjVertexIndex(tok);
        if (vi <= 0) {
          if (out_error != nullptr) {
            *out_error = "Only positive OBJ indices are supported at line " +
                         std::to_string(line_no);
          }
          return false;
        }
        const unsigned int idx = static_cast<unsigned int>(vi - 1);
        if (idx >= mesh.positions.size()) {
          if (out_error != nullptr) {
            *out_error = "Face index out of range at line " + std::to_string(line_no);
          }
          return false;
        }
        face.push_back(idx);
      }
      if (face.size() < 3) {
        continue;
      }
      for (std::size_t i = 1; i + 1 < face.size(); ++i) {
        mesh.indices.push_back(face[0]);
        mesh.indices.push_back(face[i]);
        mesh.indices.push_back(face[i + 1]);
      }
    }
  }

  if (mesh.empty()) {
    if (out_error != nullptr) {
      *out_error = "OBJ mesh is empty: " + path;
    }
    return false;
  }
  mesh.texcoords.assign(mesh.positions.size(), glm::vec2(0.0F));
  *out_mesh = std::move(mesh);
  if (out_error != nullptr) {
    out_error->clear();
  }
  return true;
}

}  // namespace param06
