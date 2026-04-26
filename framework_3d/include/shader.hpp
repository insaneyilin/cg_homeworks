#pragma once

#include <glm/glm.hpp>
#include <string>

namespace framework3d {

// Small RAII wrapper around a linked GLSL program.
class ShaderProgram {
 public:
  ShaderProgram() = default;
  ShaderProgram(const std::string& vertex_src, const std::string& fragment_src);
  ~ShaderProgram();

  ShaderProgram(const ShaderProgram&) = delete;
  ShaderProgram& operator=(const ShaderProgram&) = delete;
  ShaderProgram(ShaderProgram&& other) noexcept;
  ShaderProgram& operator=(ShaderProgram&& other) noexcept;

  void use() const;
  unsigned int id() const { return program_; }

  void set_mat4(const std::string& name, const glm::mat4& value) const;
  void set_vec3(const std::string& name, const glm::vec3& value) const;
  void set_float(const std::string& name, float value) const;

 private:
  unsigned int program_ = 0;
};

}  // namespace framework3d
