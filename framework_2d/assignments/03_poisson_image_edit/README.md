# 作业 03 — Poisson 图像融合（`poisson_edit_03`）

本作业实现 **Seamless cloning**：矩形域，或 **在源图上定义多边形、在目标图上平移粘贴**；**Importing / Mixing gradients**；离散 **4-邻域 Laplacian** 与目标 **Dirichlet** 边界；源 **双线性** 采样 \(f^*\)。多边形在目标上的掩膜由 **`polygon_raster`** 填充。作业命名空间 **`poissonedit`**；参数见 **`PoissonOptions`**。

## 目录结构

| 路径 | 说明 |
|------|------|
| **`app/`** | `PoissonApp`（`poisson_app.hpp` / `.cpp`）：ImGui 侧栏、文件对话框、选区参数、结果窗口拖动、求解计时。 |
| **`core/`** | `sampler.*` 双线性采样；`polygon_raster.*` 多边形光栅化；`poisson_solve.*` 矩形预分解 / 多边形每解重装 `SimplicialLLT`，RGB 分通道。 |
| **根目录** | `main.cpp`：程序入口。 |

## Include 约定

`CMakeLists.txt` 将作业根目录、**`app/`**、**`core/`** 都加入 `target_include_directories`，因此源码采用扁平 include（例如 `#include "poisson_app.hpp"`、`#include "poisson_solve.hpp"`）。

## 数据流

```mermaid
flowchart LR
  UI[PoissonApp_ImGui] --> Params[src_rect_dst_rect_WH]
  Params --> Build[assemble_b_per_RGB]
  Build --> Solve[Eigen_SimplicialLLT_solve]
  Solve --> Out[write_interior_to_Image]
  Out --> View[ImageView_upload]
```

当 **(W, H)** 固定且矩形完全落在两张图像内部时，**Laplacian 系数矩阵**可复用；拖动粘贴区域时仅需更新 **RHS** 并重新回代求解。

## 构建

在 `framework_2d/` 目录下执行：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target poisson_edit_03
./build/poisson_edit_03
```

依赖 **Eigen3**（头文件 + CMake 包 `Eigen3::Eigen`）。在 macOS 上可使用 Homebrew 安装：`brew install eigen`。当前 `framework_2d/CMakeLists.txt` 已补充常见前缀路径以便发现 Eigen。

## 作业说明与报告

正式要求与实验报告位于仓库根目录：

- [`homeworks/03_possion_image_edit/README.md`](../../../homeworks/03_possion_image_edit/README.md)（作业 handout，沿用课程目录拼写）
- [`homeworks/03_possion_image_edit/report.md`](../../../homeworks/03_possion_image_edit/report.md)
