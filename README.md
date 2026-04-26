# cg_homeworks

Computer Graphics Homeworks adapted from https://github.com/USTC-CG/USTC_CG_25/ 

| Path | Description |
|---|---|
| `framework_2d/` | 2D image processing + ImGui framework (GLFW + OpenGL 3.3 Core) |
| `framework_3d/` | 3D homework framework (camera/mesh/shader + ImGui) |
| `homeworks/` | Homework specs and reports |

## Quick Start

### 1 Initialize submodules

```bash
git submodule update --init --recursive
```

### 2 Build `framework_2d` (example)

```bash
cmake -S framework_2d -B framework_2d/build -DCMAKE_BUILD_TYPE=Release
cmake --build framework_2d/build -j
./framework_2d/build/demo
```

### 3 Build `framework_3d` (example)

```bash
cmake -S framework_3d -B framework_3d/build -DCMAKE_BUILD_TYPE=Release
cmake --build framework_3d/build -j
./framework_3d/build/demo_3d
```

## Homework Index

Each homework keeps a self-contained spec and report in `homeworks/`, while implementation code lives in `framework_2d/assignments/` or `framework_3d/assignments/`.

| Homework | Spec | Report |
|---|---|---|
| 01 Minidraw | `homeworks/01_minidraw/README.md` | `homeworks/01_minidraw/report.md` |
| 02 Image Warping | `homeworks/02_image_warping/README.md` | `homeworks/02_image_warping/report.md` |
| 03 Poisson Image Edit | `homeworks/03_possion_image_edit/README.md` | `homeworks/03_possion_image_edit/report.md` |
| 04 Bezier Curve | `homeworks/04_beizer_curve/README.md` | `homeworks/04_beizer_curve/report.md` |
| 05 Minimal Surfaces | `homeworks/05_minimal_surfaces/README.md` | `homeworks/05_minimal_surfaces/report.md` |
| 06 Surface Parameterization | `homeworks/06_surface_parameterization/README.md` | `homeworks/06_surface_parameterization/report.md` |
| 07 Laplacian Editing | `homeworks/07_laplacian_editing/README.md` | `homeworks/07_laplacian_editing/report.md` |

## Notes

- Main development/testing target is macOS (Apple Silicon supported).
- For framework code, comments/log messages are expected to be in English.
- Keep generated artifacts (such as `build/`) out of version control.
