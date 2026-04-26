# 作业 01：MiniDraw — 设计报告

## 1. 设计思路

### 1.1 目标

在 **`framework_2d`** 提供的 `App` + GLFW + Dear ImGui 主循环之上，实现一个 **2D 矢量画图** 程序：支持直线、轴对齐矩形、轴对齐椭圆、闭合多边形与自由折线；通过 **抽象基类 `Shape`** 与派生类 **多态绘制**；并提供描边/填充/线宽、对象选取、平移与 **控制柄编辑**（线端点、矩形/椭圆包络角点、多边形顶点）。

### 1.2 模块划分

| 模块 | 路径 | 职责 |
|------|------|------|
| 图元与样式 | `framework_2d/assignments/01_minidraw/shape.hpp`、`shapes.hpp`、`shapes.cpp` | `Style`（描边色、填充色、线宽、是否填充）；`Shape` 接口；`Line` / `RectShape` / `EllipseShape` / `PolygonShape` / `FreehandShape` |
| 应用与交互 | `minidraw_app.hpp`、`minidraw_app.cpp` | 工具栏、画布、`std::vector<std::unique_ptr<Shape>>` 管理、命中测试顺序、拖拽与预览 |
| 入口 | `main.cpp` | 构造 `MinidrawApp` 并 `run()` |

命名空间 **`minidraw`** 与库命名空间 **`framework2d`** 分离；图元几何均存储在 **画布局部坐标**（子窗口左上角为原点），绘制时加上 **屏幕空间画布原点** 偏移后写入 `ImDrawList`。

### 1.3 坐标与绘制

- 画布使用 `InvisibleButton` 占据可用区域，用 `GetMousePos() - canvas_p0` 得到局部坐标。
- `Shape::draw(ImDrawList*, ImVec2 canvas_origin)` 将局部点变换到屏幕：`screen = canvas_origin + local`。
- `PushClipRect` 限制绘制在画布内，避免预览线画出边界。

## 2. 关键实现

### 2.1 多态与集合

所有图元继承 `Shape`，统一接口：

- `draw`：提交 ImGui 绘制原语（`AddLine`、`AddRect`、`AddEllipse` / `AddEllipseFilled`、`AddConcavePolyFilled` + `AddPolyline` 等）。
- `hit_test`：用于选取与点击测试（线段距离阈值、矩形环带/内部、椭圆归一化半径、多边形射线法 + 边距离、折线到各段距离）。
- `bounds`：返回自定义 **`BBox`（min/max）**，避免依赖 `imgui_internal.h` 中的 `ImRect`。
- `translate`：平移图元几何（选中后整体拖动）。

文档容器：`std::vector<std::unique_ptr<Shape>> shapes_`，遍历时以 **基类指针** 调用虚函数，满足多态要求。

### 2.2 选取与深度

自 **后向前** 遍历 `shapes_`，第一个 `hit_test` 为真的图元作为 **最上层** 命中，实现简单叠放顺序（后加入者在上）。

### 2.3 控制柄与编辑

选中图元后，在 `draw` 中绘制黄色小圆作为 **视觉控制柄**；在 `MinidrawApp` 中用 `dynamic_cast` 区分类型，实现 `pick_handle_on_shape` / `update_handle`：

- **Line**：两端点索引 0/1。
- **RectShape / EllipseShape**：包围盒四角 0–3，`set_corner` 内部再 **规范化 min/max**。
- **PolygonShape**：每个顶点一个柄，`set_point` 更新 `std::vector<ImVec2>`。

选取工具下：**先**检测当前选中图元上的柄（优先级高于“点击空白取消选中”的歧义场景通过先测柄解决），否则做顶层命中并进入 **平移** 或 **柄拖拽**。

### 2.4 各工具交互

| 工具 | 行为 |
|------|------|
| Line / Rectangle / Ellipse | 在画布上 **按下—拖动—释放** 完成；过小尺寸丢弃 |
| Polygon | **左键**加点；**右键**或侧栏 **Finish polygon** 或 **Enter**（≥3 点）闭合入库 |
| Freehand | 左键按下后移动采样（距离平方阈值），释放时若 ≥2 点则入库 |
| Select | 点击选中；拖主体平移；拖柄编辑；**Delete** 或侧栏删除选中 |

侧栏 **ColorEdit / Slider / Checkbox** 实时写回 **当前选中** 图元的 `Style`；选中切换时从图元 **读回** UI，保证一致。

### 2.5 填充多边形

凹多边形使用 ImGui 的 **`AddConcavePolyFilled`**，避免 `AddConvexPolyFilled` 在凹形上错误三角化。

## 3. 构建与运行

在仓库中已配置 CMake 目标 **`minidraw_01`**：

```bash
cd framework_2d
git submodule update --init --recursive   # 若尚未初始化子模块
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j --target minidraw_01
./build/minidraw_01
```

若系统未安装 GLFW，请参考 `framework_2d/README.md` 使用 Homebrew 或子模块 GLFW。

## 4. 结果展示

![screenshot](figures/minidraw.png)

## 5. 已知限制与后续改进

- **旋转与缩放**：当前仅实现 **平移** 与 **柄驱动的形状编辑**；全局旋转矩阵可作为扩展。
- **撤销/重做**：未实现；可用命令栈或快照 `shapes_` 做轻量 undo。
- **Z 序调整**：当前顺序即叠放顺序，可增加“置顶/置底”按钮交换 `vector` 元素。
- **自由曲线平滑**：现为折线采样，可接 Catmull-Rom 或降采样优化存储。

## 6. 学习收获（软件设计与代码实现）

### 6.1 软件设计

- **稳定抽象边界**：用 `Shape` 统一「画什么、点是否落在图上、包围范围、如何平移」，把 **几何语义** 留在各派生类，把 **文档与工具状态**（当前工具、选中索引、拖拽模式）留在 `MinidrawApp`。这样新增一种图元时，主要增量在 `shapes.*`，应用层只补充创建路径与（若需要）柄映射，而不是在 UI 里堆 `switch(type)`。
- **坐标模型**：坚持 **画布局部坐标 + 单一 `canvas_origin` 变换到屏幕**，使命中测试与几何编辑在同一空间内完成，避免「逻辑在屏幕空间、数据在别的空间」导致的 off-by-one 与缩放后失效；也为将来加画布缩放/平移预留了集中变换点。
- **交互优先级**：选取流程上 **先测选中图元上的控制柄，再做自顶向下的 `hit_test`**，减少「想拖顶点却变成拖整块」的歧义；叠放顺序用 **向量尾端即顶层** 的简单约定，用最小数据结构满足课程场景。
- **与框架解耦**：作业逻辑放在 **`minidraw`** 命名空间，不污染 **`framework2d`** 的公共头文件；框架只负责窗口与帧循环，符合「库稳定、作业可替换」的仓库约定。

### 6.2 代码实现

- **多态容器**：`std::vector<std::unique_ptr<Shape>>` 配合虚函数 `draw` / `hit_test` / `translate`，遍历时用基类接口即可完成重绘与整体移动，体现 **开闭原则** 的一侧：扩展新图元不必改统一绘制循环。
- **类型分发与柄编辑**：柄的几何含义因图元而异，实现上在 `MinidrawApp` 内用 **`dynamic_cast`** 做 `pick_handle_on_shape` / `update_handle`。这是 **可运行、易读** 的做法；若图元种类继续增加，可改为 `Shape` 上可选的虚接口（如 `handle_count` / `set_handle`）或 visitor，以收敛分支并便于单元测试。
- **命中与性能**：线段/折线用 **到线段的距离平方** 与阈值比较，避免重复 `sqrt`；多边形填充命中用 **射线法**，描边命中仍走边距离，在图元数量不大时足够流畅。
- **与 ImGui 对齐**：填充凹多边形选用 **`AddConcavePolyFilled`**，直接利用绘制列表内建能力，而不是手写三角剖分；裁剪用 **`PushClipRect`**，与 **`InvisibleButton`** 的输入区域一致，减少「看得见点不着」的问题。
- **状态与输入**：各工具用 **少量布尔与向量缓存**（如 `line_dragging_`、`polygon_pts_`）表达「进行中」的交互，在 **`IsMouseClicked` / `IsMouseDragging` / `IsMouseReleased`** 上分层处理；选取工具的 **平移在画布外仍可跟手**（不强制 `hovered`），改善连续拖拽体验。

### 6.3 小结

整体上，本作业让我把 **OO 多态** 与 **小型交互状态机** 落在一个真实 GUI 循环里：设计侧强调 **抽象边界与坐标一致性**，实现侧强调 **与 ImGui 输入/绘制 API 的贴合** 和 **可读的扩展点**。后续若做撤销或变换矩阵，仍可在不大改 `Shape` 核心接口的前提下迭代。

## 7. 总结

本作业在 **`framework_2d::App`** 上实现 **MiniDraw**：以 **`Shape` 多态** 组织图元，ImGui 画布 + `ImDrawList` 完成矢量显示与交互，覆盖作业要求的 **线/矩/椭圆/多边形/自由绘制**、**样式**、**选取**、**平移**与 **顶点（柄）编辑**。工程路径与 `homeworks/01_minidraw/README.md` 约定一致：实现位于 **`framework_2d/assignments/01_minidraw/`**，报告位于本文件。
