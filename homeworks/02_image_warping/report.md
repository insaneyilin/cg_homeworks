# 作业 02：图像变形 — 设计报告

## 1. 目标与模块

在 **`framework_2d`** 上实现 **控制点对驱动的 2D 逆映射 warping**：**IDW**、**RBF（TPS）**；数学层与 **OpenCV / 栅格采样 / UI** 分离。扩展实现 **规则网格上的分片线性加速**、**凸 cage 上的 WP/MV/DH 广义重心**、**OpenCV `cv::Subdiv2D` 剖分 + 三角形内重心插值** 两级管线，以及 **`cv::remap`** 与 **`goodFeaturesToTrack`** 可选特征点。

| 模块 | 路径（`assignments/02_image_warping/` 下） | 职责 |
|------|------|------|
| 抽象与散点 warper | `warpers/warper.hpp`, `warpers/idw_warper.*`, `warpers/rbf_warper.*` | `IWarper::backward(dst→src)`；IDW 反距离加权；TPS 组装 `(n+3)×(n+3)` 系统并 `fit` |
| 稠密求解 | `core/dense_solve.*` | 部分选主元高斯消元 |
| 采样 | `raster/image_sampler.*` | `framework2d::Image` 双线性 + clamp |
| 扫描线 | `raster/scanline_raster.*` | 三角形水平求交 + 像素枚举（辅以 `point_in_triangle` 断言式过滤） |
| 网格 warp | `mesh/mesh_warp.*` | 规则 `(nx+1)×(ny+1)` 顶点；顶点处调用 `IWarper`；两三角剖分 + 光栅化 |
| 广义重心 | `cage/generalized_barycentric.*` | Wachspress 乘积面积权、Mean value（Floater）、DH（质心扇形 + 图调和近似） |
| OpenCV 集成 | `opencv/triangulation_opencv.*`, `opencv/opencv_backend.*` | `Subdiv2D`、`remap`、角点特征 |
| 应用 | `app/warp_app.*`, `main.cpp` | ImGui、模式切换、计时 |

命名空间 **`imagewarp`**；注释与界面文案为 **英文**。

## 2. 逆映射数学

- 控制点对 **源锚点 `p_i`**、**当前柄位置 `q_i`**（均在输出/图像像素坐标系）。定义 **backward** `T`，满足 **`T(q_i)=p_i`**。输出图像在像素 **(x,y)**（像素中心）处采样 **`source(T(x,y))`**。
- **IDW**：`T(y)=Σ w_i(y) p_i`，`w_i ∝ (‖y−q_i‖²+ε)^{−p/2}`，归一化。
- **RBF（TPS）**：`φ(r)=r²log(r²)`（`r→0` 取 0）；对每个坐标分量解  
  `[K+λI, Q; Qᵀ, 0][c;d]=[p_coords;0]`，`Q` 行为 `[1, q_x, q_y]`；求值  
  `T(y)=Σ c_j φ(‖y−q_j‖)+d₀+d₁y_x+d₂y_y`。对角 **ridge λ** 提高病态稳定性。

## 3. OOP 与分层

- **`IWarper`** 仅依赖 **`Vec2` / `ControlPair`**，不依赖 `Image` 或 `cv::Mat`。
- **`opencv_backend`** 单独翻译图像、`build_remap_maps`、`remap`，满足主 README 中「数学与 OpenCV 分层」要求。

## 4. Bonus A：网格 + 扫描线

- 每个 quad 拆为 **两三角形**；输出域三角形顶点 `out`，对应 **源域**顶点 `src`（由 `IWarper.backward(out)` 刷新）。
- 对输出三角形 `(o0,o1,o2)` 扫描线枚举像素，**重心**得到 `src_uv`，再双线性采样。
- **性能**：UI 中记录 **scatter CPU 全像素**、**OpenCV remap**、**mesh 光栅化** 毫秒数；mesh 在顶点数远小于像素数时显著快于全像素 `backward`（具体数值依赖机器与分辨率）。

## 5. Bonus B：WP / MV / DH + Subdiv2D

- **Wachspress**：对严格凸多边形，`w_i ∝ Π_{j∉{i−1,i}} max(Area(y,v_j,v_{j+1}), ε)` 后归一化。
- **Mean value**：标准 `tan(α_{i−1}/2)+tan(α_i/2))/‖v_i−y‖` 公式。
- **Discrete harmonic（实现说明）**：在 **质心扇形三角化** 上，用 **图上调和** 近似：内部点对 cage 位移用 **MV** 或所选坐标一致延拓；扇区内对 **三个扇区顶点** 做重心混合，再归一化（见代码注释与 Hormann 综述对照）。
- **剖分**：`cv::Subdiv2D::getTriangleList()`；**`cv::pointPolygonTest`** 用 **rest cage** 过滤外接空心三角形。与 **Triangle** 相比：**无约束 PSLG**，靠 **边界加密 + 内部网格点** 近似；**许可证**随 OpenCV，无单独 Triangle 许可文件。

## 6. 构建与运行

```bash
cd framework_2d
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target image_warping_02
./build/image_warping_02
```

- **OpenCV**（macOS 示例）：`brew install opencv`。报告中的版本号以本机 `cmake`/链接结果为准（示例曾写 4.13.0，`core` + `imgproc`）。
- **操作简述**：`Open image` 加载图。**控制点对**：在 Canvas 下方 **Edit** 条（**Scatter** 与 **Mesh** 模式均显示）中，左键空白处添加一对、左键拖动**橙色 dest** 柄编辑；**右键**在靠近某橙色柄时删除该对；侧栏 **Clear pairs** 清空全部。`Warp scatter (CPU)` 或 `Warp scatter (OpenCV remap)`；**Mesh** 下调 **Mesh cells** 后点 `Refresh mesh + warp mesh`；**Cage** 下拖动粉色 cage，`Rebuild cage tris` 后 `Warp cage (tris)`；可选 **Feature points in cage mesh** 合并角点进剖分点集。

## 7. 失败现象与缓解（简要）

| 现象 | 可能原因 | 缓解 |
|------|----------|------|
| 拉伸手撕裂/折叠 | 映射非双射、控制点过少 | 增加控制点/加密网格；减小位移 |
| 缝与黑边 | 逆映射落在图外 | clamp 采样；`remap` 常数边界 |
| RBF 不稳定 | 点共线/近乎奇异 | 增大 ridge；换 IDW |
| Subdiv 跨 cage 边 | 无约束 Delaunay | 沿 cage 加密 Steiner 点；`pointPolygonTest` 过滤 |

## 8. 已知限制

- Cage 需保持 **近似凸** 与合理顶点顺序（当前默认矩形 cage）。
- **DH** 为教学向近似，与完整 PDE 离散调和坐标在理论上不等价。
- **Scatter / Mesh** 共用同一 **Edit** 子窗口编辑控制点对（与 Source 预览分离，避免双窗口坐标系混用）；**Cage** 使用独立的 **cage_edit** 子窗口。大图实时全像素 scatter warp 仍可能卡顿。

## 9. 总结

完成了 **IDW + TPS-RBF** 的 **backward** 逆映射、**OOP 分层**、**CPU 与 OpenCV remap** 两路径、**规则网格 + 扫描线** 加速、**WP/MV/DH（含 DH 近似）+ Subdiv2D** 的 cage 管线，并在报告中记录了 **与 Triangle 的能力差异** 与 **构建复现** 信息。
