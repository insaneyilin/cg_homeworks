# framework_3d: minimal GLFW + OpenGL 3.3 Core + ImGui + GLM for macOS (Apple Silicon).
# Build: cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
# Run: ./build/demo_3d
# Dependencies: git submodule update --init --recursive (from repo root), or brew install glfw.

cmake_minimum_required(VERSION 3.20)
project(framework_3d LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

if(APPLE)
  list(APPEND CMAKE_PREFIX_PATH
       "/opt/homebrew"
       "/opt/homebrew/opt/glfw"
       "/usr/local"
       "/usr/local/opt/glfw")
endif()

find_package(glfw3 CONFIG QUIET)

if(glfw3_FOUND)
  message(STATUS "framework_3d: using system glfw3")
else()
  set(_f3d_glfw_dir "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw")
  if(NOT EXISTS "${_f3d_glfw_dir}/CMakeLists.txt")
    message(FATAL_ERROR
      "GLFW not found (brew install glfw) and submodule missing at third_party/glfw.\n"
      "From repository root run: git submodule update --init --recursive")
  endif()
  message(STATUS "framework_3d: using glfw from git submodule (third_party/glfw)")
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  add_subdirectory("${_f3d_glfw_dir}" glfw_subbuild)
endif()

set(_f3d_glm_dir "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm")
if(NOT EXISTS "${_f3d_glm_dir}/CMakeLists.txt")
  message(FATAL_ERROR
    "GLM missing under third_party/glm.\n"
    "From repository root run: git submodule update --init --recursive")
endif()
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${_f3d_glm_dir}" glm_subbuild)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
  message(FATAL_ERROR
    "Dear ImGui sources missing under third_party/imgui.\n"
    "From repository root run: git submodule update --init --recursive")
endif()

add_library(
  imgui_lib STATIC
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
  ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui_lib PUBLIC glfw)

add_library(
  framework3d STATIC
  src/app.cpp
  src/camera.cpp
  src/mesh.cpp
  src/shader.cpp
)
target_include_directories(
  framework3d PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(framework3d PUBLIC imgui_lib glfw glm::glm)

# OpenGL 3.3 Core entry points via Apple's gl3.h (see include/gl_headers.hpp).
if(NOT APPLE)
  message(FATAL_ERROR "framework_3d targets macOS (OpenGL 3.3 Core + Apple Silicon).")
endif()
target_link_libraries(framework3d PUBLIC "-framework OpenGL")

if(MSVC)
  target_compile_options(framework3d PRIVATE /W4)
else()
  target_compile_options(framework3d PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(demo_3d examples/demo_3d.cpp)
target_link_libraries(demo_3d PRIVATE framework3d)
