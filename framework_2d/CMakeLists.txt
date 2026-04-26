# framework_2d: minimal 2D image + ImGui scaffold for macOS (Apple Silicon) and others.
# Build: cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
# Run: ./build/demo
# Dependencies: git submodule update --init --recursive (from repo root), or brew install glfw.

cmake_minimum_required(VERSION 3.20)
project(framework_2d LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

# Homebrew (Apple Silicon / Intel) does not add itself to CMAKE_PREFIX_PATH by default.
if(APPLE)
  list(APPEND CMAKE_PREFIX_PATH
       "/opt/homebrew"
       "/opt/homebrew/opt/glfw"
       "/usr/local"
       "/usr/local/opt/glfw")
endif()

find_package(glfw3 CONFIG QUIET)

if(glfw3_FOUND)
  message(STATUS "framework_2d: using system glfw3")
else()
  set(_f2d_glfw_dir "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw")
  if(NOT EXISTS "${_f2d_glfw_dir}/CMakeLists.txt")
    message(FATAL_ERROR
      "GLFW not found (brew install glfw) and submodule missing at third_party/glfw.\n"
      "From repository root run: git submodule update --init --recursive")
  endif()
  message(STATUS "framework_2d: using glfw from git submodule (third_party/glfw)")
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  add_subdirectory("${_f2d_glfw_dir}" glfw_subbuild)
endif()

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
  message(FATAL_ERROR
    "Dear ImGui sources missing under third_party/imgui.\n"
    "From repository root run: git submodule update --init --recursive")
endif()

set(IGFD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/igfd")
if(NOT EXISTS "${IGFD_DIR}/ImGuiFileDialog.cpp")
  message(FATAL_ERROR
    "ImGuiFileDialog sources missing under third_party/igfd.\n"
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

# Local ImGuiFileDialogConfig.h must precede upstream includes; see third_party/ImGuiFileDialog/
add_library(imgui_igfd STATIC ${IGFD_DIR}/ImGuiFileDialog.cpp)
target_include_directories(
  imgui_igfd
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ImGuiFileDialog
  ${IGFD_DIR}
)
target_link_libraries(imgui_igfd PUBLIC imgui_lib)

add_library(
  framework2d STATIC
  src/image.cpp
  src/image_view.cpp
  src/app.cpp
)
target_include_directories(
  framework2d PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)
target_link_libraries(framework2d PUBLIC imgui_igfd imgui_lib glfw)
if(APPLE)
  target_link_libraries(framework2d PUBLIC "-framework OpenGL")
elseif(WIN32)
  target_link_libraries(framework2d PUBLIC opengl32)
else()
  find_package(OpenGL REQUIRED)
  target_link_libraries(framework2d PUBLIC OpenGL::GL)
endif()

# Eigen3: Poisson image editing (assignment 03). Homebrew: brew install eigen
if(APPLE)
  list(APPEND CMAKE_PREFIX_PATH
       "/opt/homebrew/share/eigen3/cmake"
       "/usr/local/share/eigen3/cmake")
endif()
# Eigen4+ use the same CMake package name; do not pin 3.3 (Homebrew may ship 5.x).
find_package(Eigen3 REQUIRED NO_MODULE)

if(MSVC)
  target_compile_options(framework2d PRIVATE /W4)
else()
  target_compile_options(framework2d PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(demo examples/demo.cpp)
target_link_libraries(demo PRIVATE framework2d)

add_executable(
  minidraw_01
  assignments/01_minidraw/main.cpp
  assignments/01_minidraw/minidraw_app.cpp
  assignments/01_minidraw/shapes.cpp
)
target_include_directories(
  minidraw_01 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/assignments/01_minidraw
)
target_link_libraries(minidraw_01 PRIVATE framework2d)

find_package(OpenCV REQUIRED COMPONENTS core imgproc)

set(IMAGE_WARPING_02_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/assignments/02_image_warping)
add_executable(
  image_warping_02
  ${IMAGE_WARPING_02_DIR}/main.cpp
  ${IMAGE_WARPING_02_DIR}/app/warp_app.cpp
  ${IMAGE_WARPING_02_DIR}/core/dense_solve.cpp
  ${IMAGE_WARPING_02_DIR}/warpers/idw_warper.cpp
  ${IMAGE_WARPING_02_DIR}/warpers/rbf_warper.cpp
  ${IMAGE_WARPING_02_DIR}/raster/image_sampler.cpp
  ${IMAGE_WARPING_02_DIR}/raster/scanline_raster.cpp
  ${IMAGE_WARPING_02_DIR}/mesh/mesh_warp.cpp
  ${IMAGE_WARPING_02_DIR}/cage/generalized_barycentric.cpp
  ${IMAGE_WARPING_02_DIR}/opencv/triangulation_opencv.cpp
  ${IMAGE_WARPING_02_DIR}/opencv/opencv_backend.cpp)
target_include_directories(
  image_warping_02
  PRIVATE ${IMAGE_WARPING_02_DIR} ${IMAGE_WARPING_02_DIR}/app
          ${IMAGE_WARPING_02_DIR}/core ${IMAGE_WARPING_02_DIR}/warpers
          ${IMAGE_WARPING_02_DIR}/raster ${IMAGE_WARPING_02_DIR}/mesh
          ${IMAGE_WARPING_02_DIR}/cage ${IMAGE_WARPING_02_DIR}/opencv)
target_link_libraries(image_warping_02 PRIVATE framework2d ${OpenCV_LIBS})

set(POISSON_03_DIR ${CMAKE_CURRENT_SOURCE_DIR}/assignments/03_poisson_image_edit)
add_executable(
  poisson_edit_03
  ${POISSON_03_DIR}/main.cpp
  ${POISSON_03_DIR}/app/poisson_app.cpp
  ${POISSON_03_DIR}/core/sampler.cpp
  ${POISSON_03_DIR}/core/polygon_raster.cpp
  ${POISSON_03_DIR}/core/poisson_solve.cpp
)
target_include_directories(
  poisson_edit_03
  PRIVATE ${POISSON_03_DIR} ${POISSON_03_DIR}/app ${POISSON_03_DIR}/core
)
target_link_libraries(poisson_edit_03 PRIVATE framework2d Eigen3::Eigen)

set(BEZIER_04_DIR ${CMAKE_CURRENT_SOURCE_DIR}/assignments/04_beizer_curve)
add_executable(
  bezier_curve_04
  ${BEZIER_04_DIR}/main.cpp
  ${BEZIER_04_DIR}/bezier_app.cpp
)
target_include_directories(bezier_curve_04 PRIVATE ${BEZIER_04_DIR})
target_link_libraries(bezier_curve_04 PRIVATE framework2d)
