# framework_3d

面向 **macOS（Apple Silicon / Intel）** 的精简 3D 图形脚手架，技术栈为 **GLFW + OpenGL 3.3 Core + Dear ImGui + GLM**。设计目标是覆盖 USTC Framework3D 中常用的“窗口 / 相机 / 网格 / GLSL”基础工作流，同时去掉 Polyscope、Vulkan、OpenUSD、slang、Python 等重型依赖，便于课程作业快速落地。

## 子模块（必做）

`third_party/` 下的依赖通过 **git submodule** 管理。克隆仓库后，请先在仓库根目录执行：

```bash
git submodule update --init --recursive
```

建议版本（在各子模块目录内 `git checkout` 后，在父仓库提交子模块指针）：

| 路径 | 上游仓库 | 建议版本 |
|------|----------|----------|
| `framework_3d/third_party/imgui` | [ocornut/imgui](https://github.com/ocornut/imgui) | `v1.91.8` |
| `framework_3d/third_party/glm` | [g-truc/glm](https://github.com/g-truc/glm) | `1.0.1` |
| `framework_3d/third_party/glfw` | [glfw/glfw](https://github.com/glfw/glfw) | `3.4`（仅在系统 GLFW 不可用时回退使用） |

## 环境要求

- macOS + Xcode Command Line Tools（或完整 Xcode）
- CMake **3.20+**
- 可选：通过 Homebrew 安装系统 GLFW（优先使用系统包）

```bash
brew install glfw
```

## 构建

```bash
# 若尚未初始化子模块（在仓库根目录执行）
# git submodule update --init --recursive

cmake -S framework_3d -B framework_3d/build -DCMAKE_BUILD_TYPE=Release
cmake --build framework_3d/build
```

## 运行

```bash
./framework_3d/build/demo_3d
```

## 交互说明（demo_3d）

- 左键拖拽：环绕观察（orbit）
- 鼠标滚轮：缩放距离（zoom）
- `Scene` 面板：调整背景色、物体色和光照方向

说明：示例使用 **GLSL `#version 150`**，并在程序链接阶段显式绑定顶点属性位置，以兼容 macOS OpenGL 驱动。

## 目录结构

- `include/`：公开头文件（`app.hpp`、`camera.hpp`、`mesh.hpp`、`shader.hpp`、`gl_headers.hpp`）
- `src/`：库实现
- `examples/demo_3d.cpp`：示例应用
- `third_party/`：`imgui`、`glm`、`glfw`（git submodule）

## 备注

- Apple 平台上的 OpenGL 已被标记为 deprecated，但仍可用于课程实验和轻量渲染任务。
- 当前库目标名为 `framework3d`，命名空间为 `framework3d`。
