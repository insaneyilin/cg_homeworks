# 作业 06：曲面参数化（Surface Parameterization）

## 1. 作业背景

曲面参数化的目标是为三角网格表面建立一个从 3D 曲面到 2D 参数域 \((u, v)\) 的映射，使每个顶点都拥有可用于纹理映射、重网格化、几何处理和后续优化的纹理坐标。  
在图形学实践中，参数化质量会直接影响纹理拉伸、角度畸变和面积畸变，因此“可解性 + 畸变控制 + 数值稳定性”是实现的核心。

本作业围绕两类经典方法展开：
- **固定边界参数化（Floater 框架）**：把网格边界映射到平面凸边界（圆或方形），求内部顶点坐标。
- **自由边界参数化（ARAP）**：不预先固定外边界形状，通过局部-全局迭代尽量保持局部刚性，降低形变失真。

## 2. 与本仓库框架的适配性评估

基于当前仓库，**可以在现有 `framework_3d` 上完整实现本作业**，可行性高。

### 2.1 可直接复用的能力

- `framework3d::App`：渲染循环与 ImGui 交互框架；
- `framework3d::OrbitCamera`：模型观察；
- `framework3d::Mesh`：三角网格显示（可用于显示原网格、参数化结果、纹理映射结果）；
- `framework_3d/CMakeLists.txt` 已有作业可执行目标组织方式（可按 `05` 作业模式新增 `06`）。

### 2.2 需要新增的算法模块

- 网格拓扑与边界提取（边界环、邻接信息）；
- 离散权重构建（Uniform / Cotangent / Mean Value 等）；
- 线性系统组装与求解（Eigen 稀疏矩阵）；
- ARAP 的局部步（旋转估计）与全局步（位置更新）；
- UV 结果评估（畸变指标、能量、可视化对比）；
- 纹理映射渲染管线（将参数化得到的 UV 作为纹理坐标）。

### 2.3 结论

`framework_3d` 已提供“应用壳 + 可视化壳”，本作业主要补齐“参数化算法核心”。  
建议按“先固定边界线性法，再 ARAP，再纹理对比”的顺序迭代实现。

## 3. 作业目标

1. 实现 Floater 体系中的三种曲面参数化方法（固定边界到凸域）。  
2. 实现不固定边界的 ARAP 参数化。  
3. 使用参数化结果进行纹理贴图，并比较不同参数化对纹理映射质量的影响。  
4. 在报告中给出方法说明、实验结果与误差/失真分析。

## 4. 算法原理说明

### 4.1 Floater 固定边界参数化（线性重心类方法）

给定三角网格 \(M=(V,E,F)\)，将边界顶点映射到平面凸多边形 \(\partial\Omega\)（如单位圆）。  
对于每个内部顶点 \(i\)，建立线性重心关系：

\[
\mathbf{u}_i=\sum_{j\in \mathcal{N}(i)} w_{ij}\mathbf{u}_j,\quad
\sum_{j\in \mathcal{N}(i)} w_{ij}=1,\quad w_{ij}\ge 0
\]

其中 \(\mathbf{u}_i=(u_i,v_i)\) 是顶点 \(i\) 的 2D 参数坐标，\(\mathcal{N}(i)\) 为邻域。  
将边界点作为 Dirichlet 条件后，可得到两个稀疏线性系统（分别解 \(u\) 和 \(v\)）。

在本作业中，要求实现三种权重/模型（建议）：
- **Uniform weights**：\(w_{ij}=1/\deg(i)\)，实现简单但畸变控制较弱；
- **Cotangent weights (discrete harmonic map)**：由离散 Laplace-Beltrami 构建，常见且效果较稳；
- **Mean Value Coordinates (MVC)**：对不规则网格通常更稳健，满足正权重性质。

> 说明：三种具体方法可按课程要求微调命名，但应属于 Floater 框架下的固定边界参数化实现。

### 4.2 ARAP 参数化（自由边界）

ARAP（As-Rigid-As-Possible）目标是在参数域中尽量保持每个局部邻域的刚体变换特性。  
其典型求解采用**局部-全局迭代**：

1. **Local step**：在当前 UV 上，逐顶点估计最佳旋转 \(R_i\)（2x2）；
2. **Global step**：固定 \(R_i\) 后，解稀疏线性系统更新全部 \(\mathbf{u}_i\)；
3. 重复迭代直到能量收敛或达到迭代上限。

常用 ARAP 能量可写为（示意）：
\[
E(\mathbf{u},R)=\sum_{(i,j)\in E} w_{ij}
\left\|(\mathbf{u}_i-\mathbf{u}_j)-R_i(\mathbf{x}_i-\mathbf{x}_j)\right\|^2
\]
其中 \(\mathbf{x}_i\) 是参考局部坐标，\(w_{ij}\) 为边权。  
ARAP 通常较固定边界线性法拥有更小局部形变，但计算成本更高。

### 4.3 纹理映射与结果比较

参数化完成后，使用 \((u,v)\) 作为顶点纹理坐标即可进行纹理贴图。  
比较时建议包含：
- 视觉结果：棋盘纹理是否出现明显拉伸/剪切；
- 面积畸变：三角形面积比统计；
- 角度畸变：角度变化统计或 conformal 指标；
- 收敛与性能：迭代次数、总耗时、每步耗时。

## 5. 实现要求

1. **Floater 三方法**  
   - 固定边界为凸域（圆或方形）；  
   - 三种方法可切换并可复现实验结果。  

2. **ARAP 自由边界参数化**  
   - 支持局部-全局迭代；  
   - 提供收敛信息（能量或残差曲线）。  

3. **纹理映射**  
   - 使用统一纹理（如棋盘图）对比不同方法；  
   - 提供同视角截图用于公平比较。  

4. **稳定性与鲁棒性**  
   - 对边界提取失败、线性系统不可解、数值非有限值进行检测与提示；  
   - 失败时保持已有网格状态，不写入无效结果。  

## 6. 代码组织建议（推荐）

| 内容 | 路径 |
|---|---|
| 作业要求（本文件） | `homeworks/06_surface_parameterization/README.md` |
| 实验报告 | `homeworks/06_surface_parameterization/report.md` |
| 实现代码（建议） | `framework_3d/assignments/06_surface_parameterization/` |

建议在 `framework_3d/CMakeLists.txt` 新增独立目标（例如 `surface_parameterization_06`），并链接：
- `framework3d`
- `Eigen3::Eigen`

## 7. 交付物

- 可编译运行的源码（含 CMake 配置）；
- `report.md`（方法、实验设置、结果分析、结论）；
- 至少一组模型的参数化与纹理对比截图；
- 运行命令与参数说明（便于复现）。

## 8. 评分关注点（建议自检）

- 是否完整实现“Floater 三方法 + ARAP”；
- 是否有清晰、可复现的对比实验；
- 是否同时给出视觉结果和定量分析；
- 是否保证实现稳定性与工程可维护性。

## 9. 参考文献

- M. S. Floater, *Parameterization and smooth approximation of surface triangulations*, CAGD, 1997.
- Ligang Liu, Lei Zhang, Yin Xu, Craig Gotsman, Steven J. Gortler, *A Local/Global Approach to Mesh Parameterization*, SGP, 2008.
