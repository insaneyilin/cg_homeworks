# Agent guide — `cg_homeworks`

This document orients coding agents and humans working on this repository.

## What this repo is

- Course / lab work around **computer graphics** and related C++ tooling.
- Primary maintained scaffold here: **`framework_2d/`** — a small **2D image + Dear ImGui** framework (C++20, CMake, GLFW, OpenGL 3.3 Core). See [`framework_2d/README.md`](framework_2d/README.md) for build/run and layout.
- **`framework_3d/`** — a minimal **3D** GLFW + OpenGL 3.3 Core + ImGui + GLM stack (macOS-first); third-party code is **git submodules** under `framework_3d/third_party/`. See [`framework_3d/README.md`](framework_3d/README.md).
- **`USTC_CG_25/`** may be present as upstream coursework reference; the root [`.gitignore`](.gitignore) can exclude it from this clone. Prefer evolving **`framework_2d`** for new work unless the task explicitly targets the USTC tree.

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

## Cursor-specific rules

Persistent AI rules live under **[`.cursor/rules/`](.cursor/rules/)** (`.mdc` files). They complement this file; keep both in sync when project conventions change. A short legacy entrypoint **[`.cursorrules`](.cursorrules)** points here for older Cursor setups.
