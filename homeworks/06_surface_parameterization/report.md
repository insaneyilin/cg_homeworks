作业 06：曲面参数化实验报告

## 1. 实验目标

本实验基于 `framework_3d` 实现并对比四种参数化方法：

- Floater（Uniform weights）
- Floater（Cotangent weights）
- Floater（Mean Value Coordinates, MVC）
- ARAP（free-boundary, local/global）

并将参数化得到的 UV 用于纹理映射，观察失真与稳定性差异。

## 2. 实验环境与代码组织

- 系统：macOS
- 构建系统：CMake 3.20+
- 线性代数：Eigen3
- 图形显示：GLFW + OpenGL 3.3 Core + ImGui

代码路径：

- 作业代码：`framework_3d/assignments/06_surface_parameterization/`
- 作业说明：`homeworks/06_surface_parameterization/README.md`
- 数据集：`homeworks/06_surface_parameterization/data/`

## 3. 算法实现要点

### 3.1 网格预处理

- 解析 OBJ（支持 `f v/vt/vn` 等常见索引形式）。
- 构建邻接关系与边计数，提取 boundary 顶点集合。
- 依据边界边邻接恢复有序 boundary loop（用于固定边界映射）。
- 预计算 edge cotangent sum，供 cotangent 权重与 ARAP 使用。

### 3.2 Floater 固定边界参数化

固定边界点到凸域（圆/方形），内部点解线性系统：

- Uniform：邻域等权
- Cotangent：离散调和权重
- MVC：基于局部角度与距离的 mean-value 风格权重

实现中对权重和分母做了最小值保护，避免数值退化。

### 3.3 ARAP 自由边界参数化

采用 local/global 迭代：

1. **Local step**：由当前 UV 与参考 UV 估计逐顶点 2x2 旋转（SVD）。
2. **Global step**：固定旋转后组装稀疏线性系统更新 UV。
3. 迭代直到位移变化小于容差或达到上限。

为消除刚体自由度，固定两个锚点（参考 UV 中距离最远的一对顶点）。

### 3.4 纹理映射

- 读取 `texture_test.bmp`（24-bit BMP）。
- 将求得 UV 归一化到 `[0,1]^2`。
- 在渲染管线中使用 UV 采样纹理并进行双面光照显示。

## 4. 运行方式

在仓库根目录执行：

```bash
cmake -S framework_3d -B framework_3d/build -DCMAKE_BUILD_TYPE=Release
cmake --build framework_3d/build --target surface_parameterization_06 -j4
```

GUI 运行：

```bash
./framework_3d/build/surface_parameterization_06
```

Benchmark 运行：

```bash
./framework_3d/build/surface_parameterization_06 \
  --benchmark homeworks/06_surface_parameterization/data/Nefertiti_face.obj
```

## 5. 数据与结果

测试数据：

- 网格：`homeworks/06_surface_parameterization/data/Nefertiti_face.obj`
- 纹理：`homeworks/06_surface_parameterization/data/texture_test.bmp`

Benchmark 输出（同一输入）：

- Uniform Floater：`elapsed_ms=0.521875`, `iterations=1`, `converged=true`
- Cotangent Floater：`elapsed_ms=0.392000`, `iterations=1`, `converged=true`
- MVC Floater：`elapsed_ms=0.706792`, `iterations=1`, `converged=true`
- ARAP：`elapsed_ms=0.840292`, `iterations=1`, `converged=true`

说明：

- 该数据上 ARAP 由 cotangent 初始化后快速收敛。
- 三种 Floater 都可稳定给出 UV 并完成纹理映射。
- 从耗时看，线性固定边界方法通常快于 ARAP 迭代法。

## 6. 结果分析

1. **稳定性**：固定边界法在单边界、流形网格上稳定性较好。  
2. **质量**：Cotangent 与 MVC 一般比 Uniform 在局部形变上更自然。  
3. **代价**：ARAP 具有更强局部刚性保持能力，但需要迭代，计算成本更高。  
4. **工程性**：加入边界有效性检查、非有限值检查后，失败场景可及时报错并避免污染渲染状态。  

## 7. 总结与后续改进

本次实现完成了作业要求的四类参数化方法与纹理映射对比流程，并可在当前 `framework_3d` 下独立编译运行。后续可以进一步改进：

- 增加面积/角度畸变可视化热力图；
- 支持多模型批量 benchmark；
- 对 ARAP 增加更强收敛判据与预条件加速。
