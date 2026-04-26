# 作业 02：图像变形（Image Warping）

## 概述

基于控制点对的 **2D 图像变形**：给定源图像与若干「源点 → 目标点」对应关系，构造从源域到目标域（或反向采样域）的坐标映射，对图像进行重采样以得到变形结果。本作业要求实现至少两种经典插值型 warping 方法，并用 **面向对象** 的方式把「数学变换」与「图像读写/显示」解耦。

## 工程约定（本仓库）

| 内容 | 路径 |
|------|------|
| **实现代码** | `framework_2d/assignments/02_image_warping/`（子目录说明见 [`framework_2d/assignments/02_image_warping/README.md`](../../framework_2d/assignments/02_image_warping/README.md)） |
| **可执行目标（CMake）** | `image_warping_02` |
| **作业报告** | `homeworks/02_image_warping/report.md` |
| **Bonus 说明（可选）** | [`README_bonus.md`](README_bonus.md) |

- 复用 **`framework_2d`**：`framework2d::App` 子类、图像类与 UI 等见 [`framework_2d/README.md`](../../framework_2d/README.md)；在 [`framework_2d/CMakeLists.txt`](../../framework_2d/CMakeLists.txt) 中增加可执行目标，源文件置于 `assignments/02_image_warping/`，`target_link_libraries(... PRIVATE framework2d)`，并按 [`AGENTS.md`](../../AGENTS.md) 的 **Homework layout** 设置 `target_include_directories`。
- 作业逻辑建议放在独立命名空间（例如 `imagewarp`），与 `framework2d` 区分；**源码中的注释、日志与 ImGui 文案使用英文**。
- 代码风格：**Google C++ Style**，提交前对改动文件运行 `clang-format`（`--style=Google`）。

## 依赖与 OpenCV（允许使用）

- **栅格与 UI**：默认使用脚手架提供的 **`framework2d::Image`**（加载/保存、CPU 像素访问）与 **ImGui** 做交互与显示即可满足必做。
- **允许链接 OpenCV**：你可以在作业目标中 **`find_package(OpenCV REQUIRED)`**（或 `COMPONENTS` 子集）并调用 OpenCV API，例如 **`cv::Mat`** 存图、**`cv::remap`** 做逆映射重采样、**特征检测**（角点/边缘）等。**须在 `report.md` 中写明 OpenCV 主版本号、CMake 配置方式与本机安装路径提示**，便于复现。
- **分层要求（与评分相关）**：**IDW / RBF 等 warping 的数学类** 不得与 `cv::` 调用堆在同一「上帝类」里；应保持 **「点映射 / 位移场」与「图像后端（`Image` 或 `Mat`）」分离**，便于测试与加分项中「同一 Warper、多种后端」的表述。

## 功能与算法要求

### 必做

1. **实现至少两种 warping 算法**（数学细节以课程讲义为准；以下为常见实现要点，可与讲义对照）  
   - **IDW**（Inverse distance-weighted interpolation）：用控制点处的已知位移（或目标位置），对任意点处的位移做**反距离加权**插值，使远离某控制点时该点影响衰减；需注意重合点、零距离时的数值稳定（例如加小常数 epsilon 或限定幂次）。  
   - **RBF**（Radial basis functions interpolation）：将映射的每个分量表示为径向基函数 phi(||x - p_i||) 的线性组合，并常配以低阶多项式项；系数由控制点上的插值条件确定的**线性方程组**解出。基函数可选用 r^2 log r（薄板样条型）、r、sqrt(r^2 + c^2) 等，在报告中写明所用 phi 及边界处理。

2. **线性方程组**  
   RBF（及部分推导）涉及求解线性系统：可自行实现（例如带部分选主元的高斯消元）或使用 **Eigen** 等第三方库；若引入库，在报告中说明依赖与 CMake 接入方式。

3. **面向对象设计**  
   - **抽象**：把「控制点定义的 2D 映射」抽象为与具体图像格式无关的接口（例如给定 `(x,y)` 返回映射后坐标）；避免把算法细节和 UI/像素遍历写死在同一处。  
   - **封装 / 继承 / 多态**：两种 warper 可共享基类或统一接口，由 UI 或上层调度；设计可与作业 01 的 `Shape` 层次类比，但不必机械照搬。

4. **交互与可视化（最低限度）**  
   - 能加载（或内嵌）一张图像；能添加、编辑、删除控制点对；能执行 warping 并显示结果（原图 / 结果图对比或切换即可，具体 UI 自定）。本仓库参考实现：`framework_2d` 应用中 Canvas **Edit** 条内左键添加/拖动、**右键**靠近橙色 dest 柄删除单对，侧栏 **Clear pairs** 清空全部；**Mesh** 模式下同样通过 Edit 条调整控制点后再 `Refresh mesh + warp mesh`。

### 选做（报告中注明完成度即可）

- **白缝填补**：inverse warping 后可能出现的未采样空洞，可用邻域拷贝、inpainting、最近邻搜索等思路处理；若用 OpenCV `inpaint` 或其它第三方，在报告中说明。  
- **更多 warping 方法**（如 MLS、TPS 等）或 **基于学习的变形**：属扩展；若实现，需在报告中说明依赖、数据与用法。

### Bonus（与必做独立计分或加分上限由课程规定）

进阶要求见 **[`README_bonus.md`](README_bonus.md)**：网格分片加速变形、广义重心坐标 cage 变形、扫描线与 Triangle 三角化等；**可与 OpenCV 同工程集成**。

## 交付物

1. **可编译运行的作业目标**：CMake 配置通过；在 `report.md` 中写明构建命令、可执行文件名、基本操作步骤；若使用 OpenCV，补充版本与依赖安装说明。  
2. **`homeworks/02_image_warping/report.md`**：问题建模、类/模块划分、IDW 与 RBF 的实现要点（含所用公式与参数）、复杂度或数值注意事项、**变形效果截图**、选做与 Bonus 完成度、已知问题与总结。  
3. 若学校另有提交格式（压缩包命名、截止日期等），以教务通知为准；本仓库内以上述路径为准便于批改与复现。

## 评分关注点（自检）

- 两种算法是否 **正确实现** 且结果 **稳定**（退化控制点、边界等）。  
- **数学层与图像层是否解耦** 清晰，是否体现合理的 OOP 结构（而非仅为「两个函数」）。  
- UI 是否 **可用**、报告是否 **对照需求** 说明完成度与实验现象；若使用 OpenCV，**分层与复现说明**是否清楚。
