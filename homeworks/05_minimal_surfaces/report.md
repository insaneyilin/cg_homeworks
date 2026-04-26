# 作业 05 实验报告：Minimal Surfaces

## 1. 作业目标与完成情况

本次作业要求实现将网格曲面转化为极小曲面的两种方法，并比较性能，同时给出以封闭边界为约束的极小曲面求解结果。  
本实现在 `framework_3d` 中完成，已实现：

1. 局部方法（Local iterative, uniform Laplacian Jacobi）；
2. 全局方法（Global harmonic solve, sparse linear system）；
3. 自动识别边界顶点并固定边界；
4. 结果可视化（ImGui + OpenGL）与性能统计；
5. 基于 `obj_data/Bunny_head.obj` 的实验对比。

## 2. 代码组织

- 目标程序：`framework_3d/build/minimal_surface_05`
- 主要代码目录：`framework_3d/assignments/05_minimal_surfaces/`
  - `core/mesh_io.*`：OBJ 读取（支持 `f v/vt/vn`）
  - `core/topology.*`：邻接构建、边界/内部顶点划分
  - `core/minimal_surface_solver.*`：局部法与全局法
  - `core/normal_util.*`：法线重建并上传渲染网格
  - `app/minimal_surface_app.*`：交互 UI 与渲染
  - `main.cpp`：入口；支持 `--benchmark`

## 3. 极小曲面原理

极小曲面（Minimal Surface）是指在给定边界条件下，使曲面面积达到局部最小的曲面。  
其经典连续形式满足平均曲率为零：

\[
H = 0
\]

从变分角度看，极小曲面是面积泛函的驻点。对固定边界的曲面参数化 \(\mathbf{x}(u,v)\)，若对所有满足边界不变的微小扰动一阶变分为零，则可得到对应的 Euler-Lagrange 条件。在线性化与离散实现中，常转化为“坐标函数满足调和条件”。

在离散三角网格上，常见处理是固定边界顶点，仅优化内部顶点，使离散 Dirichlet 能量最小：

\[
E(\mathbf{v}) = \frac{1}{2}\sum_{(i,j)\in \mathcal{E}} w_{ij}\|\mathbf{v}_i-\mathbf{v}_j\|^2
\]

当采用 uniform 权重 \(w_{ij}=1\) 时，对内部顶点的最优性条件可写为离散拉普拉斯方程：

\[
\deg(i)\mathbf{v}_i-\sum_{j\in N(i)}\mathbf{v}_j=0,\quad i\in \Omega_{int}
\]

这也是本作业中“局部迭代法”和“全局线性系统法”的共同理论基础：  
- 局部法：反复执行“内部点更新为邻域平均”，逐步逼近调和解；  
- 全局法：一次性求解线性方程组，直接得到离散调和解。

## 4. 算法设计

### 4.1 网格与边界处理

对三角网格构建顶点邻接表。对每条无向边统计出现次数：
- 出现 1 次 => 边界边；
- 边界边两端点 => 边界顶点；
- 其余 => 内部顶点。

极小曲面求解时固定边界顶点，仅更新内部顶点位置。

### 4.2 局部方法（Local）

对每个内部顶点执行迭代更新：

\[
\mathbf{v}_i^{(k+1)}=\frac{1}{|N(i)|}\sum_{j\in N(i)}\mathbf{v}_j^{(k)}
\]

其中 \(N(i)\) 为顶点 \(i\) 的一环邻居。  
实现采用 Jacobi 形式；每轮记录最大位移作为收敛指标。

### 4.3 全局方法（Global）

构建离散调和方程（uniform Laplacian）：

\[
\deg(i)\mathbf{v}_i-\sum_{j\in N(i)}\mathbf{v}_j=0,\quad i\in \Omega_{int}
\]

将边界项移到右端后，对 \(x/y/z\) 三个分量分别求解稀疏线性系统。  
实现中使用 Eigen `SparseLU`（先分解，再对三个右端求解）。

## 5. 三角化与边界曲线说明

本次测试数据 `Bunny_head.obj` 已是三角网格，因此不需要重新三角化。  
“封闭边界曲线”由网格边界环自动识别得到，作为 Dirichlet 固定边界。  
因此求解结果满足“在给定封闭边界约束下的极小曲面”要求。

## 6. 实验设置

- 数据：`homeworks/05_minimal_surfaces/obj_data/Bunny_head.obj`
- 网格规模（读取结果）：
  - 顶点数：438
  - 三角形数：876
- Benchmark 命令：

```bash
cmake -S framework_3d -B framework_3d/build -DCMAKE_BUILD_TYPE=Release
cmake --build framework_3d/build --target minimal_surface_05
./framework_3d/build/minimal_surface_05 --benchmark homeworks/05_minimal_surfaces/obj_data/Bunny_head.obj
```

- Benchmark 参数：
  - local: `max_iterations=1200`, `tolerance=1e-5`
  - global: 一次稀疏分解 + 三分量回代

## 7. 实验结果与对比

一次实测输出如下：

- `method=local_iterative elapsed_ms=3.663417 iterations=1200 max_disp=1.157690167e-05 converged=false`
- `method=global_harmonic elapsed_ms=1.590542 iterations=1 max_disp=9.272865206e-02 converged=true`

对比分析：

1. **速度**  
   全局法在该规模网格上耗时约 1.59 ms，局部法 1200 轮迭代约 3.66 ms。  
   在本次参数下，全局法更快。

2. **收敛行为**  
   局部法为渐进收敛，1200 轮后最大位移 \(1.16\times10^{-5}\)，已接近阈值 \(10^{-5}\) 但未完全达到。  
   全局法一次求解直接达到调和解，收敛判定为 true。

3. **稳定性**  
   局部法实现简单、数值稳定，但精度依赖迭代次数；  
   全局法需要稀疏矩阵组装与分解，复杂度更高，但在本任务中更高效。

4. **曲面质量**  
   两者都在固定边界下得到平滑曲面；当局部法迭代次数足够大时，结果会逐渐逼近全局调和解。

## 8. 可视化与交互

程序提供以下交互：

- 载入 OBJ 路径并重新计算；
- 方法切换（Local / Global）；
- 局部法参数调节（迭代次数、容差）；
- 显示时间、迭代、最大位移、边界/内部点数量；
- 鼠标左键旋转、滚轮缩放。

## 9. 问题与改进方向

1. 当前局部法使用 uniform Laplacian，可进一步替换为 cotangent Laplacian 提升几何一致性。  
2. 边界处理目前基于“输入网格已有边界环”，后续可加入“用户手工输入 3D 多边形 + 平面约束三角化”的完整流程。  
3. 可补充能量曲线记录（Dirichlet energy vs iteration）用于更系统的收敛分析。  
4. 可加入多组网格统计，形成规模-耗时曲线。

## 10. 小结

本次在 `framework_3d` 中完成了极小曲面两种典型求解路线：局部迭代法与全局线性系统法。  
在 `Bunny_head.obj` 上的实验表明：全局法在当前规模下更快且一次收敛；局部法更直观易实现，但需要更多迭代以达到同等精度。整体实现满足作业要求并具备继续扩展的基础。
