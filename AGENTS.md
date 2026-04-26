# Agent guide — `cg_homeworks`

This document orients coding agents and humans working on this repository.

## What this repo is

- Course / lab work around **computer graphics** and related C++ tooling.
- Primary maintained scaffold here: **`framework_2d/`** — a small **2D image + Dear ImGui** framework (C++20, CMake, GLFW, OpenGL 3.3 Core). See [`framework_2d/README.md`](framework_2d/README.md) for build/run and layout.
- **`framework_3d/`** — a minimal **3D** GLFW + OpenGL 3.3 Core + ImGui + GLM stack (macOS-first); third-party code is **git submodules** under `framework_3d/third_party/`. See [`framework_3d/README.md`](framework_3d/README.md).
- **`homeworks/`** holds **human-facing assignment specs and reports** (Markdown). **`framework_2d/assignments/`** (and optionally **`framework_3d/assignments/`**) holds **graded implementation code** that reuses the frameworks—see [Homework layout](#homework-layout) below.

## Homework layout

Use this split for new homework unless the user specifies otherwise:

| Role | Location | Notes |
|------|----------|--------|
| **Requirements / handout text** | `homeworks/<NN>_<short_name>/README.md` | What to build, rubric-style bullets; language can match the course (e.g. Chinese). See [Homework spec documents](#homework-spec-documents-handout-readme) below. |
| **Written report** | `homeworks/<NN>_<short_name>/report.md` | Design, key implementation, screenshots (paths or `figures/`), reflection. |
| **Code + app entry** | `framework_2d/assignments/<NN>_<short_name>/` for **2D / ImGui** work | Subclass `framework2d::App`, use ImGui / `Image` as needed; **do not** put one-off homework headers under `framework_2d/include/` unless promoting a reusable library API. |
| **3D variant** | `framework_3d/assignments/<NN>_<short_name>/` | Same idea: link `framework3d` (or the subproject’s library target), keep course logic out of `framework3d` public headers unless shared. |

**CMake**: add an **`add_executable(<target>)`** in the relevant framework’s `CMakeLists.txt`, list sources under `assignments/...`, `target_link_libraries(... PRIVATE framework2d)` (or `framework3d`), and set `target_include_directories(... PRIVATE ...)` so includes resolve next to the assignment sources (see below for flat vs. structured trees).

**Namespaces**: keep **`framework2d` / `framework3d`** for the scaffolds; use a **dedicated namespace** for assignment-only code (e.g. `minidraw`) so course code stays grep-friendly and merge-safe.

### Assignment code tree (flat vs. subfolders)

- **Small homework** (e.g. early assignments): keep sources **flat** under `assignments/<NN>_<short_name>/` and a **single** `target_include_directories(... PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/assignments/<NN>_<short_name>)` so `#include "foo.hpp"` resolves next to the `.cpp` files.
- **Larger / multi-module homework**: use **subdirectories** by role (examples: `app/` for `App` + ImGui, `core/` for math and small types, `warpers/` or `solvers/` for interchangeable algorithms, `raster/` or `gpu/` for sampling, `integration/` or `opencv/` for third-party backends). Keep **`main.cpp` at the assignment root** unless there is a strong reason not to.
- **CMake for subfolders**: list each `.cpp` with its path (e.g. `assignments/02_image_warping/app/warp_app.cpp`). Set `target_include_directories` to **`PRIVATE` the assignment root and every subdirectory that contains headers** used with **basename-only** includes (`#include "mesh_warp.hpp"`). That keeps call sites unchanged while grouping files for readers; **avoid duplicate basenames** across those include roots.
- **Assignment `README.md`** (recommended when the tree is not flat): use a stable mini-template so different assignments read consistently:
  - **Title + target**: `Assignment <NN> — <name> (\`<cmake_target>\`)`, one-line scope.
  - **Layout table**: path -> responsibility (`app/`, `core/`, integration dirs, `main.cpp`).
  - **Include/CMake convention**: explain `target_include_directories` roots and basename includes.
  - **Data-flow sketch**: 4-6 node Mermaid (UI -> build/solve -> output/view) or equivalent dependency sketch.
  - **Build section**: run commands from `framework_2d/` or `framework_3d/`, list key dependency packages (e.g. Eigen/OpenCV) and install hint.
  - **Cross-links**: point back to `homeworks/<NN>_<short_name>/README.md` and `report.md`.
  - **Language**: README body can follow the course/user language (Chinese is fine); keep code identifiers, paths, and commands literal.
- **Cross-linking**: In `homeworks/<NN>_<short_name>/README.md`, the “implementation path” row may link to `framework_2d/assignments/<NN>_<short_name>/README.md` when that file exists.

### Homework spec documents (handout README)

- **Self-contained**: State goals, deliverables, and grading-style bullets so a reader does not need an external course tree. Link **only** paths and docs that live in **this** repository (e.g. [`AGENTS.md`](AGENTS.md), [`framework_2d/README.md`](framework_2d/README.md), sibling `homeworks/...`, `framework_*d/assignments/...`).
- **No external handout dependencies**: Do **not** link to, require, or assume access to files outside this repository inside homework requirement READMEs. If material originated elsewhere, paraphrase or restate requirements here; optional upstream reading stays outside the spec file.
- **Consistent pattern** (recommended): short overview; table mapping **spec / report / code** paths; bullets for CMake target, dedicated assignment namespace, English comments/logs in framework code (see [C++ and CMake conventions](#c-and-cmake-conventions)); deliverables and self-check rubric.

**References**:
- Flat tree: [`homeworks/01_minidraw/README.md`](homeworks/01_minidraw/README.md) + [`framework_2d/assignments/01_minidraw/`](framework_2d/assignments/01_minidraw/) + target **`minidraw_01`** in [`framework_2d/CMakeLists.txt`](framework_2d/CMakeLists.txt).
- Structured tree: [`framework_2d/assignments/02_image_warping/README.md`](framework_2d/assignments/02_image_warping/README.md) + target **`image_warping_02`** (multi-directory `target_include_directories` in the same `CMakeLists.txt`).

## Coursework vs Framework3D (node graphs)

- Some upstream **Framework3D** workflows integrate homework via **geometry/render node graphs** and USD (`stage.usdc`, `nodes/`). This repository does not use that workflow by default.
- **Preferred workflow here**: implement **core algorithms only** (solvers, mesh operators, physics steps) in plain C++ under **`framework_3d/`** (or **`framework_2d/`** for image work)—**no node editor, no node runtime, no USD** unless the user explicitly asks for them.
- **Rendering / data**: keep a **CPU-side mesh or buffer representation** where the math lives; upload to **`framework3d::Mesh`** (or extend it) for display. Extend GPU paths only when needed (e.g. UVs for parameterization).
- **Official course submission**: if the user still submits to an external course system, published hand-ins may require extra Framework3D artifacts; that is **outside** this repo’s defaults—confirm with course staff when relevant.

## Environment defaults

- **Target OS**: macOS, including **Apple Silicon** (arm64). Prefer testing `framework_2d` and `framework_3d` there; Linux/Windows paths in CMake are secondary.
- Use **absolute paths** when invoking tools from this workspace to avoid cwd mistakes.

## C++ and CMake conventions

- **Style**: [Google C++ style](https://google.github.io/styleguide/cppguide.html) for formatting. Repository [`.pre-commit-config.yaml`](.pre-commit-config.yaml) runs `clang-format` with **`--style=Google`**. Subproject [`framework_2d/.clang-format`](framework_2d/.clang-format) is `BasedOnStyle: Google`.
- **Language in code**: Comments, log messages, and user-facing CLI prints in **`framework_2d`** / **`framework_3d`** should be **English**.
- **Public API namespace**: `framework2d` / `framework3d` (types such as `Image`, `ImageView`, `App`, `OrbitCamera`, `Mesh`, `ShaderProgram`).
- **Headers**: Flat under `framework_2d/include/` (`app.hpp`, `image.hpp`, `image_view.hpp`); implementations in **`framework_2d/src/`** with matching basenames.
- **OpenGL on Apple**: Sources that call GL may need **`GL_SILENCE_DEPRECATION`** before includes (see existing `app.cpp` / `image_view.cpp`).
- **GLSL compatibility (macOS)**: Prefer GLSL `#version 150` for OpenGL 3.3 Core paths, and do **not** rely on `layout(location=...)` in shaders. Bind vertex attribute locations in C++ before program link when needed.
- **Dependencies**: Prefer **system GLFW** via Homebrew when possible (`brew install glfw`); CMake lists common prefixes. **`framework_2d/third_party/`** holds **git submodules** for ImGui, ImGuiFileDialog, and optional GLFW; **`framework_3d/third_party/`** holds submodules for ImGui, GLM, and optional GLFW. Run `git submodule update --init --recursive` from the repo root before configuring either project; when bumping dependency versions, pin via submodule commit pointers (not FetchContent tags in CMake).

## Quality gates

Before declaring C++ work complete, when hooks are available locally:

- Run **`clang-format`** (Google) on touched files.
- Respect **pre-commit** hooks where configured (`clang-format`, `clang-tidy`, `cpplint`, etc.); fix or scope changes so they remain green.

## Agent workflow expectations

- **Run commands** to configure, build, and smoke-test (e.g. `cmake --build framework_2d/build`) instead of only suggesting commands.
- **Build hygiene**: After switching dependency strategy (e.g., FetchContent -> submodule), remove stale build dirs and re-configure from scratch to avoid `_deps` cache interference.
- **Keep changes focused**: match existing patterns; avoid unrelated refactors and unsolicited new docs (this `AGENTS.md` and Cursor rules are explicit exceptions when requested).
- **Do not commit** `framework_2d/build/` or other generated trees; keep them git-ignored or out of version control.
- **ImGui / multi-child input**: If several `BeginChild` (or image) regions in one frame share **global drag indices** and map **screen mouse → image/canvas space** using each region’s `GetItemRectMin()`, only **one** region should own pick/drag/release for that state **or** record which child started the drag and update positions only there—otherwise a second pass recomputes coordinates with the wrong origin and **control handles jump or drift**.

## Practical patterns (from recent homework implementations)

- **Minimal-surface / harmonic solve guardrails**: For `framework_3d` mesh solvers with fixed boundaries, explicitly validate that boundary vertices exist before solving. If boundary set is empty, fail with a clear message instead of updating render buffers with invalid geometry.
- **Numerical safety before visualization**: After sparse solves, verify vertex coordinates are finite (`isfinite`) before writing back positions, recomputing normals, or refocusing camera. On failure, keep previous mesh and surface a status message in UI.
- **Solver benchmark mode**: For assignment apps with expensive or iterative solves, provide a non-GUI benchmark entry (e.g. `--benchmark <obj_path>`) so metrics can be reproduced headlessly and copied into reports.
- **Camera UX for mesh processing apps**: Orbit + zoom alone is often insufficient after topology/shape updates. Prefer orbit (LMB) + pan (RMB) + zoom (wheel), and auto-focus camera (center + distance from AABB) after load/solve/reset.
- **Two-sided mesh inspection**: For open or thin surfaces where back faces matter, render with two-sided visibility in assignment apps (disable culling in pass and/or two-sided shading) to avoid “disappearing mesh” during orbit.
- **Report reproducibility**: Keep report dataset path, mesh statistics, benchmark command, and numeric results synchronized with the app default/test dataset whenever test files change.

## Cursor-specific rules

Persistent AI rules live under **[`.cursor/rules/`](.cursor/rules/)** (`.mdc` files). They complement this file; keep both in sync when project conventions change. A short legacy entrypoint **[`.cursorrules`](.cursorrules)** points here for older Cursor setups.
