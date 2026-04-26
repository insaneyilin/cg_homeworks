# framework_2d

在 **macOS（含 Apple Silicon）** 上可用的轻量级 **2D 图像处理 + 可视化** 脚手架：CPU 端 `Image`、GPU 纹理视图 `ImageView`，以及基于 **GLFW + Dear ImGui + OpenGL 3.3 Core** 的 `App` 主循环。设计参考 `USTC_CG_25/Framework2D`，但更薄、依赖更清晰。公开 C++ API 位于命名空间 **`framework2d`**，头文件在仓库的 **`include/`** 根目录（如 `image.hpp`）。

## 功能概览

- **`framework2d::Image`**：行优先 `uint8` 栅格，支持 `load` / `save_png`、拷贝与像素访问（`stb_image` / `stb_image_write`，源码在 `third_party/`）。
- **`framework2d::ImageView`**：将 `Image` 上传到 2D 纹理，并在 ImGui 中用 `draw_imgui()` 显示。
- **`framework2d::App`**：窗口、事件与 ImGui 帧循环；子类重写 `frame()` 写 UI 与逻辑。
- **示例**：`examples/demo.cpp`（可选命令行图片路径，否则生成棋盘格图案；**Open image** 通过 [ImGuiFileDialog](https://github.com/aiekick/ImGuiFileDialog) 选择文件）。

## Git 子模块（必做）

Dear ImGui、ImGuiFileDialog 与本仓库内的 **GLFW 回退源码** 通过 **git submodule** 放在 `third_party/`。克隆本仓库后请在**仓库根目录**执行：

```bash
git submodule update --init --recursive
```

建议将子模块固定在课程所用版本（在各自目录内 `git checkout` 后于父仓库提交子模块指针）：

| 路径 | 远端 | 建议 tag / 分支 |
|------|------|-----------------|
| `framework_2d/third_party/imgui` | [ocornut/imgui](https://github.com/ocornut/imgui) | `v1.91.8` |
| `framework_2d/third_party/igfd` | [aiekick/ImGuiFileDialog](https://github.com/aiekick/ImGuiFileDialog) | `v0.6.8` |
| `framework_2d/third_party/glfw` | [glfw/glfw](https://github.com/glfw/glfw) | `3.4`（仅当未使用 Homebrew GLFW 时由 CMake `add_subdirectory` 编译） |

本地覆盖配置仍放在 **`third_party/ImGuiFileDialog/ImGuiFileDialogConfig.h`**（与上游 `igfd` 目录分离，CMake 将该目录排在包含路径最前）。

## 依赖

| 组件 | 说明 |
|------|------|
| **CMake** | ≥ 3.20 |
| **C++20** 编译器 | Apple Clang（Xcode）等 |
| **GLFW 3** | 推荐 `brew install glfw`；若未安装系统包，则使用子模块 **`third_party/glfw`**（需先 `git submodule update --init`） |
| **Dear ImGui** | 子模块 **`third_party/imgui`**，不再使用 CMake FetchContent |
| **ImGuiFileDialog** | 子模块 **`third_party/igfd`**；工程内配置见 **`third_party/ImGuiFileDialog/ImGuiFileDialogConfig.h`**（默认启用 `std::filesystem`） |
| **OpenGL** | macOS 使用系统 OpenGL 框架（已弃用但仍可用） |

## 构建（macOS）

```bash
# 若尚未拉取子模块，在仓库根目录先执行：
# git submodule update --init --recursive

cd framework_2d
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

可执行文件：`build/demo`。

若 CMake 找不到 Homebrew 的 GLFW，可显式指定前缀（按需二选一）：

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/opt/homebrew;/opt/homebrew/opt/glfw"
```

## 运行

```bash
./build/demo              # 内置测试图案
./build/demo path/to.png  # 加载图片（失败则回退到图案）
```

## 目录结构

头文件目录与 `src` 中的翻译单元一一对应（同名 `.hpp` / `.cpp`）：

```
framework_2d/
  CMakeLists.txt
  include/
  ├── app.hpp
  ├── image.hpp
  └── image_view.hpp
  src/
  ├── app.cpp
  ├── image.cpp
  └── image_view.cpp
  examples/
  └── demo.cpp
  third_party/
  ├── ImGuiFileDialog/  # ImGuiFileDialogConfig.h（本地配置，优先于 igfd 默认头）
  ├── igfd/             # ImGuiFileDialog（git submodule）
  ├── imgui/            # Dear ImGui（git submodule）
  ├── glfw/             # GLFW 源码（git submodule；可选，无 brew 时使用）
  ├── stb_image.h
  └── stb_image_write.h
```

引用方式：`#include "image.hpp"` 等（在已链接 **`framework2d`** 目标、`include/` 已加入包含路径的前提下）。

CMake 目标 **`framework2d`** 使用 `PUBLIC` 导出 `include/`，因此一般只需 `target_link_libraries(your_target PRIVATE framework2d)`。

## 代码风格

仓库根目录的 [`.pre-commit-config.yaml`](../.pre-commit-config.yaml) 中对 C/C++ 使用 **Google 风格** 的 `clang-format`（`--style=Google`）。本目录下的 [`.clang-format`](.clang-format) 与之对齐，可在提交前对 `include/`、`src/`、`examples/` 运行格式化。

## 与 USTC Framework2D 的关系

- **相似**：图像 + ImGui 预览、作业向「窗口 + 一帧一更新」结构。
- **更简**：无 GLAD；纹理侧直接使用平台 OpenGL 头；GLFW 优先用系统包，否则用子模块 GLFW；ImGui / ImGuiFileDialog 由 **git submodule** 管理；核心 API 收敛为 `Image` / `ImageView` / `App` 三个类型。

## 许可说明

- 本项目示例与框架代码以你所在课程/仓库许可为准。
- `stb_image` / `stb_image_write` 遵循其各自授权（见 `third_party` 内文件头）。
