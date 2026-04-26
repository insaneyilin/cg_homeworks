#include "mesh.hpp"

#include "gl_headers.hpp"

#include <cmath>
#include <numbers>

namespace framework3d {

Mesh::~Mesh() { release_gl(); }

Mesh::Mesh(Mesh&& other) noexcept
    : vao_(other.vao_), vbo_(other.vbo_), ebo_(other.ebo_), index_count_(other.index_count_) {
  other.vao_ = 0;
  other.vbo_ = 0;
  other.ebo_ = 0;
  other.index_count_ = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
  if (this != &other) {
    release_gl();
    vao_ = other.vao_;
    vbo_ = other.vbo_;
    ebo_ = other.ebo_;
    index_count_ = other.index_count_;
    other.vao_ = 0;
    other.vbo_ = 0;
    other.ebo_ = 0;
    other.index_count_ = 0;
  }
  return *this;
}

void Mesh::release_gl() {
  if (ebo_ != 0) {
    glDeleteBuffers(1, &ebo_);
    ebo_ = 0;
  }
  if (vbo_ != 0) {
    glDeleteBuffers(1, &vbo_);
    vbo_ = 0;
  }
  if (vao_ != 0) {
    glDeleteVertexArrays(1, &vao_);
    vao_ = 0;
  }
  index_count_ = 0;
}

void Mesh::set_geometry(const std::vector<float>& interleaved_pos_normal,
                        const std::vector<unsigned int>& indices) {
  release_gl();
  index_count_ = indices.size();

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glGenBuffers(1, &ebo_);

  glBindVertexArray(vao_);

  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER,
                 static_cast<ptrdiff_t>(interleaved_pos_normal.size() * sizeof(float)),
                 interleaved_pos_normal.data(), GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<ptrdiff_t>(indices.size() * sizeof(unsigned int)), indices.data(),
               GL_STATIC_DRAW);

  constexpr int stride = 6 * static_cast<int>(sizeof(float));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(3 * sizeof(float)));

  glBindVertexArray(0);
}

void Mesh::draw() const {
  if (vao_ == 0 || index_count_ == 0) {
    return;
  }
  glBindVertexArray(vao_);
  glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(index_count_), GL_UNSIGNED_INT, nullptr);
  glBindVertexArray(0);
}

Mesh Mesh::unit_cube() {
  const float p = 0.5F;
  // 8 corners with averaged normals (smooth-ish cube) — use 24 verts with face normals for
  // crisp shading.
  const std::vector<float> data = {
      // +X
      p,  -p, -p, 1, 0, 0, p, p, -p, 1, 0, 0, p, p, p, 1, 0, 0, p, -p, p, 1, 0, 0,
      // -X
      -p, -p, -p, -1, 0, 0, -p, -p, p, -1, 0, 0, -p, p, p, -1, 0, 0, -p, p, -p, -1, 0, 0,
      // +Y
      -p, p, -p, 0, 1, 0, -p, p, p, 0, 1, 0, p, p, p, 0, 1, 0, p, p, -p, 0, 1, 0,
      // -Y
      -p, -p, -p, 0, -1, 0, p, -p, -p, 0, -1, 0, p, -p, p, 0, -1, 0, -p, -p, p, 0, -1, 0,
      // +Z
      -p, -p, p, 0, 0, 1, p, -p, p, 0, 0, 1, p, p, p, 0, 0, 1, -p, p, p, 0, 0, 1,
      // -Z
      -p, -p, -p, 0, 0, -1, -p, p, -p, 0, 0, -1, p, p, -p, 0, 0, -1, p, -p, -p, 0, 0, -1,
  };
  const std::vector<unsigned int> idx = {
      0,  1,  2,  2,  3,  0,   // +X
      4,  5,  6,  6,  7,  4,   // -X
      8,  9,  10, 10, 11, 8,   // +Y
      12, 13, 14, 14, 15, 12,  // -Y
      16, 17, 18, 18, 19, 16,  // +Z
      20, 21, 22, 22, 23, 20,  // -Z
  };
  Mesh m;
  m.set_geometry(data, idx);
  return m;
}

Mesh Mesh::uv_sphere(int slices, int stacks) {
  slices = std::max(3, slices);
  stacks = std::max(2, stacks);
  std::vector<float> data;
  std::vector<unsigned int> idx;
  data.reserve(static_cast<std::size_t>((slices + 1) * (stacks + 1) * 6));

  const float pi = std::numbers::pi_v<float>;
  for (int iy = 0; iy <= stacks; ++iy) {
    float v = static_cast<float>(iy) / static_cast<float>(stacks);
    float phi = v * pi;
    float sp = std::sin(phi);
    float cp = std::cos(phi);
    for (int ix = 0; ix <= slices; ++ix) {
      float u = static_cast<float>(ix) / static_cast<float>(slices);
      float theta = u * (2.0F * pi);
      float st = std::sin(theta);
      float ct = std::cos(theta);
      float nx = sp * ct;
      float ny = cp;
      float nz = sp * st;
      float x = nx;
      float y = ny;
      float z = nz;
      data.push_back(x);
      data.push_back(y);
      data.push_back(z);
      data.push_back(nx);
      data.push_back(ny);
      data.push_back(nz);
    }
  }

  auto ring_start = [&](int ring) { return ring * (slices + 1); };
  for (int iy = 0; iy < stacks; ++iy) {
    for (int ix = 0; ix < slices; ++ix) {
      unsigned int a = static_cast<unsigned int>(ring_start(iy) + ix);
      unsigned int b = static_cast<unsigned int>(ring_start(iy) + ix + 1);
      unsigned int c = static_cast<unsigned int>(ring_start(iy + 1) + ix + 1);
      unsigned int d = static_cast<unsigned int>(ring_start(iy + 1) + ix);
      idx.push_back(a);
      idx.push_back(b);
      idx.push_back(d);
      idx.push_back(b);
      idx.push_back(c);
      idx.push_back(d);
    }
  }

  Mesh m;
  m.set_geometry(data, idx);
  return m;
}

}  // namespace framework3d
