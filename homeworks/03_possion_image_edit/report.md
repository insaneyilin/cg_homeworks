# 作业 03：Poisson 图像融合 — 设计报告

## 1. 目标与模块

在 **`framework_2d`** 上实现 **Poisson / seamless cloning** 中 **Importing Gradients** 的矩形选区融合：在目标图矩形域 \(\Omega\) 内以 **目标图** 为 **Dirichlet 边界**，在域内用 **5 点离散 Laplacian** 使结果与源图在对应点的 **Laplacian** 一致，并保留 **同一尺寸** 下稀疏矩阵的 **预分解** 以支持拖动时反复求解。程序名为 **`poisson_edit_03`**。

| 模块 | 路径（`framework_2d/assignments/03_poisson_image_edit/` 下） | 职责 |
|------|------|------|
| 双线性采样 | `core/sampler.*` | `Image` 上 `clamp` 到边界的双线性，用于 \(f^*\) |
| 方程与求解 | `core/poisson_solve.*` | 构造 \(A\)、\(b\)；矩形域 `SimplicialLLT` 缓存；多边形域每解 `compute`；Importing / Mixing；RGB 三通道 |
| 多边形光栅 | `core/polygon_raster.*` | 将平移到目标后的多边形栅格化为掩膜 |
| 应用 | `app/poisson_app.*`, `main.cpp` | ImGui；源图编辑多边形 / 结果图平移粘贴；矩形模式拖动 |

命名空间 **`poissonedit`**；**界面与日志为英文**（与仓库规范一致）。

## 2. 数学与离散

- 设源图为 \(f^*\)，目标背景为 \(g\)。在 \(\Omega\) 的 **最外一圈** 为边界 \(\partial\Omega\)，**内部** 为待求未知 \(u\)。
- **5 点 Laplacian**（4 邻域）下，**Importing Gradients** 的离散式与「令 \(u\) 与 \(f^*\) 的离散 Laplace 在内部一致、边界取 \(g\)」相同，可写为对每个内部像素  
  \[
  4u_p - \sum_{q\sim p} u_q
  = 4f^*_p - \sum_{q\sim p} f^*_q
  + \sum_{\text{近邻在 }\partial\Omega} g_{q} .
  \]
- **对应关系**：选区在目标上左上角为 \((d_x, d_y)\)、在源上为 \((s_x, s_y)\)、宽高 \((W,H)\)。目标像素 \((X,Y)\) 在 \(\Omega\) 上时，\(f^*\) 在 **\((X + s_x - d_x, Y + s_y - d_y)\)** 处以 **双线性** 取值（本实现中采样坐标取像素中心一侧的浮点值以配合双线性核）。
- **权矩阵**：对固定 \((W,H)\) 时，**内部**网格连通方式不变，\(\;A\;\) 与矩形位置无关，仅随 **\(W,H\)**（以及「是否有内部点」即 \(W,H \ge 3\)）而变。拖动时若只平移不改动宽高，\(\;A\;\) 不变、仅 **\(b\;\)** 随源/目标在边界与 \(f^*\) 的取值变化。实现中对固定 \((W,H)\) 在全局缓存中 **`compute(A)` 一次**（见 `g_cache`），多帧仅重算 `b` 与三通道 `solve`。

## 3. 实现与 Eigen

- 未知量行序：\(\;idx = j\cdot n_i + i\;\)（\(\,n_i=W-2\,\) 为内宽），每通道独立一 **SPD** 系统，使用 `Eigen::SparseMatrix<double>` + `Eigen::SimplicialLLT` 的 `compute`。
- 输出：若输入为 **RGBA**，RGB 为方程解，**A 通道** 保持目标图克隆的 \(\alpha\)。
- 依赖：通过 CMake **`find_package(Eigen3)`** 链接 `Eigen3::Eigen`。本机 Homebrew 提供的 Eigen 为 **3.x/5.x** 均可，CMake 中不钉死 3.3 小版本（避免与 5.x 的 Config 不兼容）。

## 4. 复现

```bash
cd framework_2d
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target poisson_edit_03
./build/poisson_edit_03
```

- 若未安装 Eigen，可先安装（如 macOS：`brew install eigen`），再重跑 `cmake`。
- 在 **Controls** 中可打开 **源图 / 目标图**（会规范为 4 通道以一致）；**Canvas** 左为源、右为结果；**绿色框** 为目标上粘贴区域，在框附近左键拖动能 **平移** 选区，若勾选 **Auto re-solve** 会实时重算。侧边栏有 **Run Poisson** 与 **Last solve time (ms)**。

## 5. 选做

- **Mixing gradients**：在矩形与多边形域上已实现。对每条 **4-邻域边** 在源差分 \((f^*_p - f^*_q)\) 与目标差分 \((g_p - g_q)\) 间按 **绝对值更大者** 取边差，再对边求和并加上 Dirichlet 边界项，与 Importing 在「全取源差分」时退化一致。
- **复杂边界（多边形）**：`core/polygon_raster.*` 用 **像素中心射线法** 填充多边形得到掩膜；在掩膜诱导的子图上组装 **度数随邻域变化** 的 Laplacian，每次求解对多边形域 **重新 `SimplicialLLT::compute`**（未做与矩形同级的符号分解缓存）。**UX**：多边形顶点在 **源图** 上编辑（左键加点、右键删末点）；目标域上的粘贴位置由 **`(dst_r_x, dst_r_y)`** 表示 bbox 左上角平移，可在侧栏调节或在 **结果图** 上拖动平移（与矩形拖动一致的手感）。

## 6. 截图

（在仓库中可新建 `homeworks/03_possion_image_edit/figures/`，下表路径可按需补图。）

| 图 | 说明 |
|----|------|
| `figures/poisson_before.png` | 未融合/仅目标；或融合前对比 |
| `figures/poisson_after.png` | 同一选区在另一位置融合后 |
| `figures/poisson_ui.png` | 主界面与绿色选区、计时 |

## 7. 已知与反思

- **选区** 需完全落在两幅图内；\(\,W,H < 3\,\) 无内点则无法列方程。
- **大分辨率、大** \(\;W\!\times\!H\;\) 时单次求解会明显变重；可进一步降分辨率预览或限制交互区域。
- **拖动** 时在框附近按下左键以开启拖拽，避免在栏外误触。
