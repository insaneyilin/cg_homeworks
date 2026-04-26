#pragma once

#include <cstddef>
#include <vector>

namespace framework3d {

// Indexed triangle mesh (interleaved position + normal, 6 floats per vertex).
class Mesh {
 public:
  Mesh() = default;
  ~Mesh();

  Mesh(const Mesh&) = delete;
  Mesh& operator=(const Mesh&) = delete;
  Mesh(Mesh&& other) noexcept;
  Mesh& operator=(Mesh&& other) noexcept;

  void set_geometry(const std::vector<float>& interleaved_pos_normal,
                    const std::vector<unsigned int>& indices);
  void draw() const;

  static Mesh unit_cube();
  static Mesh uv_sphere(int slices, int stacks);

 private:
  void release_gl();

  unsigned int vao_ = 0;
  unsigned int vbo_ = 0;
  unsigned int ebo_ = 0;
  std::size_t index_count_ = 0;
};

}  // namespace framework3d
