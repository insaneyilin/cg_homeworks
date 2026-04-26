# 作业 02 Bonus：网格加速变形 + 广义重心 Cage 变形

本页为 **选做加分**，与 [`README.md`](README.md) 中必做（IDW、RBF、OOP、基础 UI）**解耦**；完成度与加分上限由课程规定。你可只做其中一条轨道，或两条都做并按文末「组合」说明集成。

**依赖**：**允许并推荐使用 [OpenCV](https://opencv.org/)** 处理栅格、`remap`、角点/边缘、`cv::Subdiv2D`（Delaunay 三角剖分）等（版本与 CMake 写入 `report.md`）。本仓库参考实现 **不** 引入 Shewchuk Triangle 源码，剖分由 **OpenCV `Subdiv2D`** 完成（约束边弱于 Triangle，需沿 cage 加密采样点）。数学与 UI 仍以 **`framework_2d`** 为主工程。

**阅读**：M. S. Floater, K. Hormann, *A General Construction of Barycentric Coordinates over Convex Polygons*, AGC 2006；以及 [K. Hormann 重心坐标资料页](http://www.inf.usi.ch/faculty/hormann/barycentric/)（公开网页）。扫描线算法参考任意《计算机图形学》教材中多边形填充章节。

---

## Bonus A：基于网格的分片线性 Image Warping（加速）

### 动机

全图对每个像素调用非线性 warper（IDW/RBF）代价高，难以实时拖动大量控制柄。在 **稀疏网格顶点** 上求映射或位移，**单元内**用 **仿射 / 重心坐标** 插值，可把「每像素非线性」降为「每顶点非线性 + 片内线性」。

### 任务要求

1. **网格拓扑**（至少实现一种）  
   - **规则四边形网格**：将图像矩形域划分为 `M×N` 四边形；每个 cell 用 **双线性** 或 **拆成两个三角形 + 重心坐标**。  
   - **（进阶）** 在显著几何结构附近 **加密采样**（可用 OpenCV 角点/边缘或自实现 Sobel+NMS），其余区域较稀疏，再对点集做 **Delaunay / 约束三角剖分** 得到三角网格。

2. **与必做 Warper 衔接**  
   - 在 **网格顶点** 上调用作业 02 已实现的 **IDW、RBF**；若有第三种全局 warper（如 TPS、MLS），**优先复用同一抽象接口**，顶点处几乎不改类实现，只改「调用频率与调用点」。  
   - 片内像素：由顶点目标位置插值得到该像素的 **源采样坐标** 或 **位移**，再对原图 **重采样**（自写双线性或 `cv::remap`）。

3. **扫描线算法**  
   - 对 **三角形**（或教材中可简化为扫描线处理的单调多边形）边界，用 **扫描线 + 活跃边表** 枚举内部像素，得到「待变形像素列表」或逐行填充；**禁止**仅以「遍历全图像素 + 点在三角形内判断」作为唯一实现（可保留作对照 / 单元测试）。

4. **实验与报告**  
   - **性能对比**：同一图像与控制点下，「全像素非线性 warping」与「网格顶点非线性 + 片内线性」的耗时或帧率（表格）。  
   - **失败案例**：折叠、缝隙、模糊、大位移不稳定等；**现象 + 原因分析 + 至少一种缓解思路**（加密网格、子步、平滑顶点场等，实现或仅设计均可）。

### OpenCV 在本轨道中的典型用法（可选组合）

- `cv::Mat` 与 `cv::remap` 做逆映射；`goodFeaturesToTrack` / `cornerHarris` 等辅助特征对齐网格；**Warper 数学类仍须与 `cv::` 分层**（与主 README 一致）。

---

## Bonus B：平面多边形的广义重心坐标与 Cage 变形

### 任务要求

1. **阅读**：理解 Floater–Hormann 框架下 **凸多边形 cage** 上的广义重心坐标构造（作业实现范围默认 **凸 cage**；非凸情形可作为扩展并在报告中说明已知问题）。

2. **实现三种重心坐标**（对凸多边形 cage、对任意内部查询点输出权重，权重和为 1，注意边界与数值稳定）  
   - **Wachspress (WP)**  
   - **Mean value (MV)**  
   - **Discrete harmonic (DH)**

3. **Cage-based image deformation**  
   - 用户编辑 **cage 多边形顶点**；内部像素（或网格顶点）用上述权重对 **cage 顶点位移**（或目标位置）插值，得到变形；**实时拖动**时有可接受帧率，并在报告中说明瓶颈（权重计算 / 光栅化 / `remap` 等）。

4. **三角剖分（OpenCV `Subdiv2D`）与两级插值**  
   - 使用 **`cv::Subdiv2D`** 对 **cage 顶点 + 内部 Steiner 点**（规则网格或 `goodFeaturesToTrack`）做 Delaunay，`getTriangleList()` 取三角形；可用 **`cv::pointPolygonTest`** 过滤凸 cage 外三角形。  
   - **cage 顶点**：由当前 cage 直接给出输出位置；**内部剖分顶点**：用选定 **WP/MV/DH** 在 **rest cage** 上插值 **位移场** 得到变形后位置。  
   - **三角形内部像素**：对变形后三角形顶点做 **重心坐标**，映射回 rest 三角形顶点，再双线性采样源图。  
   - 在报告中说明：剖分输入、与 Triangle 类库的 **能力/许可** 对比（若曾对比）。

5. **OOP**  
   - 例如 `IBarycentricCoordinates2D` + `WachspressCoordinates` / `MeanValueCoordinates` / `DiscreteHarmonicCoordinates`，与 `CageDeformer`、`Triangulation`、`ImageWarpPipeline` 分离；与 Bonus A 的网格类尽量 **复用扫描线 / 采样** 模块。

---

## 两轨道组合（加分建议）

若 **Bonus A 与 Bonus B 均完成**，建议在同一程序中提供模式切换或管线串联，例如：

- **外边界**：用户编辑凸 **cage**（Bonus B）。  
- **内部**：Triangle 剖分；三角顶点由 cage 权重更新；三角形内仍用 **线性重心**（Bonus A 与 B 的衔接点）。  
- **可选**：仅在细网格顶点上调用 IDW/RBF，内部全为线性（进一步加速）。

在 `report.md` 中用 **示意图 + 一小节「数据流」** 说明模块边界与 OpenCV 使用位置。

---

## Bonus 交付物

1. **代码**：可放在 `framework_2d/assignments/02_image_warping/` 子目录中，或单独 `02_image_warping_bonus/` 等，但须在 **同一框架的 `CMakeLists.txt`** 中增加可执行目标并在 `report.md` 写明目标名。  
2. **`report.md` 中的 Bonus 小节**：算法要点、OpenCV 与 Triangle 版本、扫描线正确性说明（小图或单测）、性能表、截图、失败案例与组合架构（若两条都做）。  
3. **学术诚信**：论文与网页资料须在报告中引用；第三方代码若借用须注明范围。

---

## Bonus 评分关注点（自检）

- 扫描线是否为 **正统枚举** 而非全屏暴力；三角形内插值是否与顶点数据一致。  
- 三种广义重心在 **凸 cage** 上是否 **稳定、和为 1**；拖动是否流畅。  
- Warper / 重心 / OpenCV 是否 **分层清晰**；复现说明是否足够。  
- 实验是否 **对照需求** 覆盖性能与 artifact 分析。
