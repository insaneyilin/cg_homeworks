# 作业 03：Poisson 图像融合（Poisson Image Editing）

## 概述

本作业要求实现基于梯度域重建的图像融合算法：将源图像中的选定区域拷贝到目标图像时，不直接拷贝像素值，而是通过求解稀疏线性方程组在目标域内重建像素，从而减轻边界拼接痕迹，实现更自然的融合结果。

## 工程约定（本仓库）

| 内容 | 路径 |
|------|------|
| **作业要求文档** | `homeworks/03_possion_image_edit/README.md` |
| **作业报告** | `homeworks/03_possion_image_edit/report.md` |
| **实现代码** | `framework_2d/assignments/03_poisson_image_edit/` |
| **可执行目标（CMake）** | `poisson_edit_03` |

- 复用 `framework_2d` 脚手架（窗口、渲染循环、ImGui 交互等），参考 [`framework_2d/README.md`](../../framework_2d/README.md)。
- 在 [`framework_2d/CMakeLists.txt`](../../framework_2d/CMakeLists.txt) 中添加作业可执行目标 `poisson_edit_03`，并 `target_link_libraries(... PRIVATE framework2d Eigen3::Eigen)`（需已安装 Eigen，见 `report.md` 复现说明）。
- 作业逻辑建议使用独立命名空间（例如 `poissonedit`），与 `framework2d` 区分；源码中的注释、日志、界面提示统一使用英文。
- 代码风格遵循 Google C++ Style，提交前对改动文件运行 `clang-format --style=Google`。

## 功能要求

### 必做

1. **Poisson Image Editing（矩形边界）**
   - 实现矩形选区下的 Poisson 融合流程。
   - 至少完成 **Seamless Cloning - Importing Gradients**（导入源图像梯度）方案。

2. **实时交互**
   - 支持拖动融合区域（或其锚点）并实时更新结果预览。
   - 交互过程中程序保持稳定，不出现明显卡顿或闪烁。

3. **稀疏线性系统求解**
   - 根据离散 Poisson 方程构建稀疏线性方程组。
   - 使用 Eigen 或等价方案完成求解，并在实现中考虑效率（如矩阵预分解复用）。

### 选做（Optional）

- **Mixing Gradients**：实现梯度混合策略（例如逐像素选择更强梯度）以增强边缘保真度。
- **复杂边界**：支持非矩形区域（如多边形蒙版），可使用扫描线光栅化等方法生成区域约束。

## 目的与学习要点

- 理解梯度域编辑与 Poisson 重建的基本思想。
- 学习使用 Eigen 处理大型稀疏线性方程组。
- 掌握预分解与重复求解场景下的性能优化思路。
- （选做）理解多边形扫描线转换在图像编辑任务中的应用。

## 交付物

1. **可编译运行的程序**：包含可执行目标，能够完成图像融合交互与结果展示。
2. **实验报告**：在 `homeworks/03_possion_image_edit/report.md` 中说明：
   - 问题建模与算法流程；
   - 方程构建与求解器选择；
   - 关键实现细节与性能优化；
   - 融合效果截图（建议包含失败/对比案例）；
   - 选做项完成情况与已知问题。
3. 若课程另有提交格式要求（如命名、截止时间），按课程通知执行；本仓库以内路径为准用于复现与评阅。

## 自检清单（评分关注点）

- 基础融合结果是否自然，边界是否平滑过渡。
- 方程构建与求解是否正确、稳定（边界条件处理是否合理）。
- 交互是否可用（拖动、更新、重绘逻辑清晰）。
- 工程结构是否清楚（算法层、UI 层、数据层职责明确），报告是否完整对应要求。
