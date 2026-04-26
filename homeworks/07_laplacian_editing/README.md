# 作业 07：Laplacian Mesh Editing

## 1. 作业背景

Laplacian Mesh Editing 是几何处理中的经典交互式编辑方法。  
它的核心思想是：与其直接优化顶点绝对坐标，不如优先保持每个顶点相对邻域的“局部几何细节”（Laplacian differential coordinates），再通过少量控制点约束实现大尺度形变。

相较于仅做平滑或全局刚体变换，这种方法能在“拖动局部区域”时更好地保留原网格细节，因此常用于：
- 交互式形状调整（pose/edit）；
- 局部变形与细节保持；
- 几何建模中的草图式编辑流程。

本作业参考论文：
- Olga Sorkine et al., *Laplacian Surface Editing*, SGP 2004.

## 2. 与当前仓库框架的适配性评估

结论：**可以基于当前 `framework_3d` 实现，整体可行性高**。  
原因是框架已经具备“渲染 + 相机 + UI + 稀疏求解依赖”的主干，作业主要补齐“交互选点 + 约束编辑求解”两个模块。

### 2.1 已有可复用能力

- `framework3d::App` + ImGui：可直接承载控制面板、模式切换、参数调节；
- `framework3d::OrbitCamera`：已有轨道交互（orbit/pan/zoom）；
- `framework3d::Mesh`：可用于原网格与编辑后网格显示；
- `framework_3d/CMakeLists.txt` 已配置 `Eigen3::Eigen`，适合稀疏线性系统求解；
- `05/06` 作业已有拓扑构建、数值稳定性检查、可执行目标组织范式，可直接复用工程结构。

### 2.2 需要新增的关键能力

1. **顶点选择交互（本作业重点差距）**
   - 当前作业模板尚未内置 `SelectFixed` / `SelectHandles` 选择器；
   - 需要实现射线拾取（ray casting）或屏幕空间最近点拾取；
   - 需要维护三类集合：`free`、`fixed`、`handle`，并提供可视化高亮。

2. **Laplacian 编辑求解器**
   - 构建离散 Laplacian（建议先 uniform/cotangent 二选一，再扩展）；
   - 组装约束系统（固定点 + 控制点目标位置）；
   - 稀疏求解并回写顶点位置；
   - 对非有限值、奇异系统等异常做失败保护。

3. **交互编辑闭环**
   - 拖动 handle 时实时或准实时重算；
   - 支持 reset、保存结果、状态提示（收敛/耗时/失败原因）。

### 2.3 实现建议

- 代码位置建议：`framework_3d/assignments/07_laplacian_editing/`
- CMake 目标示例：`laplacian_editing_07`
- 命名空间建议：`lapedit07`（避免污染 `framework3d`）

## 3. 算法原理（Laplacian Mesh Editing）

设网格为 \(M=(V,E,F)\)，顶点坐标为 \(\mathbf{x}_i \in \mathbb{R}^3\)。

### 3.1 Laplacian 微分坐标

对每个顶点 \(i\)，定义离散 Laplacian（以加权邻域差分表示）：

\[
\boldsymbol{\delta}_i = \mathbf{x}_i - \sum_{j \in \mathcal{N}(i)} w_{ij}\mathbf{x}_j
\]

其中 \(\mathcal{N}(i)\) 是一环邻域，\(w_{ij}\) 为邻接权重（可选 uniform 或 cotangent 归一化形式）。  
\(\boldsymbol{\delta}_i\) 描述“顶点相对于邻域”的局部细节，因此对平移不敏感，并能较好表征局部形状特征。

### 3.2 约束驱动重建

编辑时希望新顶点 \(\mathbf{x}'\) 既保持原有 Laplacian 细节，又满足用户约束：

- `fixed`：固定点位置不变；
- `handle`：控制点移动到用户指定目标位置。

可写成最小二乘问题（示意）：

\[
\min_{\mathbf{x}'} \sum_i \left\|L\mathbf{x}'_i - \boldsymbol{\delta}_i\right\|^2
\quad
\text{s.t.}\quad
\mathbf{x}'_k=\hat{\mathbf{x}}_k,\;k\in \mathcal{C}
\]

其中 \(L\) 是离散 Laplacian 矩阵，\(\mathcal{C}\) 是约束顶点集合。  
通常通过增广系统或大权重软约束求解三个坐标分量（x/y/z）对应的稀疏线性方程组。

### 3.3 旋转/尺度不变扩展（理解项）

基础 Laplacian 编辑在大角度旋转下可能出现细节失真。  
论文中的改进思路是局部估计旋转（及可选尺度），再构建与局部变换一致的差分坐标，从而提升大变形下的保形效果。  
本作业可先完成基础版，再尝试该扩展作为加分项。

## 4. 任务要求

1. **阅读并理解论文方法**  
   明确 differential coordinates、约束求解、交互流程三部分。

2. **实现基础 Laplacian Mesh Editing 管线**
   - 网格读取与邻接构建；
   - Laplacian 矩阵组装；
   - 约束系统求解；
   - 编辑结果实时显示。

3. **实现顶点选择与交互**
   - 提供 `SelectFixed` 与 `SelectHandles` 两种模式；
   - 可添加/取消顶点选择；
   - 拖动 handle 并触发形变更新。

4. **稳定性与工程质量**
   - 异常情况有明确提示（空约束、系统不可解、数值异常）；
   - 求解失败时保留上一帧有效网格，避免渲染坏数据；
   - 代码命名规范、模块职责清晰，体现 OOP 组织。

## 5. 交付物

| 内容 | 路径 |
|---|---|
| 作业要求（本文件） | `homeworks/07_laplacian_editing/README.md` |
| 实验报告 | `homeworks/07_laplacian_editing/report.md` |
| 实现代码（建议） | `framework_3d/assignments/07_laplacian_editing/` |

提交时至少包含：
- 可编译运行的源码与 CMake 配置；
- 交互演示截图（固定点/控制点可视化、编辑前后对比）；
- 报告中的方法说明、实验设置、结果分析与反思。

## 6. 报告建议内容

- 方法概述：从 Laplacian 坐标到约束重建的数学流程；
- 系统实现：数据结构、选点交互、线性系统组装；
- 实验：不同控制点数量/位置下的编辑效果；
- 分析：细节保持质量、求解性能、失败案例；
- 可选加分：旋转不变 Laplacian 或更稳健的交互体验。

## 7. 提交前自检

- [ ] 能正确区分并显示 `fixed` / `handle` 顶点；
- [ ] 拖动控制点后，网格产生合理且连续的形变；
- [ ] 至少提供一组“编辑前后 + 局部放大细节”的结果对比；
- [ ] 报告中说明核心方程、约束构造方式与实现取舍；
- [ ] 工程可复现（构建命令、数据路径、操作步骤清晰）。
