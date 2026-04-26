#include "shader.hpp"

#include "gl_headers.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <cstdio>
#include <stdexcept>
#include <vector>

namespace framework3d {
namespace {

unsigned int compile_shader(unsigned int type, const char* src) {
  unsigned int shader = glCreateShader(type);
  glShaderSource(shader, 1, &src, nullptr);
  glCompileShader(shader);
  int ok = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    int len = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
    std::vector<char> log(static_cast<std::size_t>(len > 0 ? len : 1));
    glGetShaderInfoLog(shader, len, nullptr, log.data());
    glDeleteShader(shader);
    throw std::runtime_error(std::string("Shader compile failed: ") + log.data());
  }
  return shader;
}

unsigned int link_program(unsigned int vs, unsigned int fs) {
  unsigned int program = glCreateProgram();
  glAttachShader(program, vs);
  glAttachShader(program, fs);
  // macOS GLSL 150 does not support layout(location=...), so bind attributes here.
  glBindAttribLocation(program, 0, "a_pos");
  glBindAttribLocation(program, 1, "a_nrm");
  glBindAttribLocation(program, 2, "a_uv");
  glLinkProgram(program);
  int ok = 0;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  if (!ok) {
    int len = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);
    std::vector<char> log(static_cast<std::size_t>(len > 0 ? len : 1));
    glGetProgramInfoLog(program, len, nullptr, log.data());
    glDeleteProgram(program);
    throw std::runtime_error(std::string("Program link failed: ") + log.data());
  }
  glDetachShader(program, vs);
  glDetachShader(program, fs);
  glDeleteShader(vs);
  glDeleteShader(fs);
  return program;
}

}  // namespace

ShaderProgram::ShaderProgram(const std::string& vertex_src,
                             const std::string& fragment_src) {
  unsigned int vs = compile_shader(GL_VERTEX_SHADER, vertex_src.c_str());
  unsigned int fs = compile_shader(GL_FRAGMENT_SHADER, fragment_src.c_str());
  program_ = link_program(vs, fs);
}

ShaderProgram::~ShaderProgram() {
  if (program_ != 0) {
    glDeleteProgram(program_);
    program_ = 0;
  }
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept : program_(other.program_) {
  other.program_ = 0;
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept {
  if (this != &other) {
    if (program_ != 0) {
      glDeleteProgram(program_);
    }
    program_ = other.program_;
    other.program_ = 0;
  }
  return *this;
}

void ShaderProgram::use() const { glUseProgram(program_); }

void ShaderProgram::set_mat4(const std::string& name, const glm::mat4& value) const {
  int loc = glGetUniformLocation(program_, name.c_str());
  if (loc >= 0) {
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(value));
  }
}

void ShaderProgram::set_vec3(const std::string& name, const glm::vec3& value) const {
  int loc = glGetUniformLocation(program_, name.c_str());
  if (loc >= 0) {
    glUniform3fv(loc, 1, glm::value_ptr(value));
  }
}

void ShaderProgram::set_float(const std::string& name, float value) const {
  int loc = glGetUniformLocation(program_, name.c_str());
  if (loc >= 0) {
    glUniform1f(loc, value);
  }
}

}  // namespace framework3d
