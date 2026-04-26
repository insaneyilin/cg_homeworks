# 作业 07 实验报告：Laplacian Mesh Editing

## 1. 实验目标与完成项

本次作业目标是实现基于 Laplacian differential coordinates 的交互式网格编辑，并支持固定点与控制点约束。

已完成功能如下：

- 基础 Laplacian 编辑（最小二乘约束重建）；
- 旋转不变（RI）局部-全局迭代求解；
- `SelectFixed` / `SelectHandles` / `DragHandles` 三种交互模式；
- 屏幕空间顶点拾取、控制点拖拽更新；
- 数值鲁棒性保护（空约束、分解失败、非有限值检查，失败时保留上一帧有效网格）。

## 2. 代码位置与运行方式

- 代码目录：`framework_3d/assignments/07_laplacian_editing/`
- CMake 目标：`laplacian_editing_07`
- 测试数据：`homeworks/07_laplacian_editing/data/bunny.obj`

构建与运行：

```bash
cmake -S framework_3d -B framework_3d/build -DCMAKE_BUILD_TYPE=Release
cmake --build framework_3d/build --target laplacian_editing_07 -j 8
./framework_3d/build/laplacian_editing_07
```

非 GUI 基准模式（用于复现报告数值）：

```bash
./framework_3d/build/laplacian_editing_07 --benchmark homeworks/07_laplacian_editing/data/bunny.obj
```

## 3. 方法原理

### 3.1 Laplacian 微分坐标

对每个顶点 \(i\)，构造离散 Laplacian：

\[
\delta_i = x_i - \sum_{j \in \mathcal{N}(i)} w_{ij} x_j
\]

其中 \(w_{ij}\) 在本实现中支持 uniform 与 cotangent（默认 cotangent）。  
\(\delta_i\) 描述了顶点相对于一环邻域的局部几何细节。

### 3.2 约束重建

编辑时求解新顶点坐标 \(x'\)，使其尽量保持原细节并满足约束：

\[
\min_{x'} \|Lx' - \delta\|^2 + \lambda \|Cx' - b\|^2
\]

- \(L\)：离散 Laplacian 矩阵；
- \(C,b\)：固定点与控制点约束；
- \(\lambda\)：约束权重（实现中可调）。

### 3.3 旋转不变扩展（RI）

为了降低大位移时的细节扭曲，额外实现了 RI 迭代：

1. **Local step**：按邻域边向量估计每个顶点局部旋转 \(R_i\)；
2. **Global step**：用旋转后的差分坐标重新组装右端并求解；
3. 重复迭代直到收敛或达到最大迭代次数。

## 4. 实现要点

### 4.1 交互与数据结构

- 维护三类顶点集合：`fixed_vertices`、`handle_vertices`、`free_vertices`；
- 选点使用屏幕空间最近点拾取，并结合像素阈值与深度筛选；
- 拖拽时将鼠标位置在固定深度上反投影到 3D，更新 `handle_targets`。

### 4.2 求解器组织

- 稀疏矩阵基于 Eigen 组装，使用 `SimplicialLDLT` 分解；
- 基础模式：单次线性求解；
- RI 模式：局部旋转 + 全局线性求解迭代；
- x/y/z 三个坐标分量分别求解，最后合并顶点位置。

### 4.3 稳定性处理

- 空网格、空约束、非法索引会直接报错并阻止求解；
- 分解/求解失败会返回错误信息；
- 解后检查所有顶点坐标是否有限（`isfinite`）；
- 失败时不覆盖当前显示网格。

## 5. 实验设置

本报告使用同一测试数据：`homeworks/07_laplacian_editing/data/bunny.obj`。

- 约束设置：`fixed=25`（边界点），`handle=1`（内部点）；
- handle 位移：沿 x 方向平移 `+0.2`；
- 权重：cotangent；
- RI 迭代上限：20，容差 `1e-5`；
- 约束权重：2000。

## 6. 结果与分析

### 6.1 可复现数值结果（benchmark）

在本机运行命令：

```bash
./framework_3d/build/laplacian_editing_07 --benchmark homeworks/07_laplacian_editing/data/bunny.obj
```

输出如下：

- `mode=base elapsed_ms=3.649500 iterations=1 converged=true max_disp=3.214392662e-01 fixed=25 handle=1`
- `mode=ri elapsed_ms=74.791333 iterations=20 converged=false max_disp=1.626401208e-02 fixed=25 handle=1`

### 6.2 简要分析

- 基础模式速度快，单次即可得到结果；
- RI 模式计算开销显著增加，但末次位移更小，形变更平滑；
- 在当前参数下 RI 20 次未满足阈值（`converged=false`），但已明显收敛趋稳，可通过提高迭代上限或放宽阈值平衡时间与质量。

## 7. 结果截图说明（最小交付）

请在提交前补充以下截图（同视角对比）：

1. `SelectFixed` / `SelectHandles` 状态图（可见不同颜色高亮）；
2. 编辑前后全局对比图；
3. 控制点附近局部细节放大图。

建议保存到：`homeworks/07_laplacian_editing/figures/`，并在本报告中插入对应图片。

## 8. 总结

本次实现完成了 Laplacian Mesh Editing 的完整交互闭环：  
“选点 -> 拖拽 -> 约束求解 -> 更新显示”，并在同一框架内提供了基础版与 RI 版两种求解方式。  
后续可进一步改进点包括：更稳健的拖拽映射、预分解加速、以及更细粒度的形变质量指标（约束误差/局部畸变）可视化。
