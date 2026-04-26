# Assignment 02 — Image warping (`image_warping_02`)

CPU-side **inverse warping** (scatter IDW/RBF, mesh acceleration, cage + OpenCV triangulation) on top of **`framework2d`**. Course namespace: **`imagewarp`**.

## Layout

| Directory | Contents |
|-----------|----------|
| **`app/`** | `WarpApp` (`warp_app.hpp` / `.cpp`): ImGui, modes, timers, canvas interaction. |
| **`core/`** | `vec2.hpp`, `control_pair.hpp`, `dense_solve.*` — small math types and dense linear solver (TPS system). |
| **`warpers/`** | `IWarper`, **IDW**, **RBF (TPS)** — point maps only; no image I/O. |
| **`raster/`** | `image_sampler.*` (bilinear on `framework2d::Image`), `scanline_raster.*` (triangle scanline fill). |
| **`mesh/`** | `MeshWarp` — regular grid, per-vertex `backward`, piecewise-linear rasterization. |
| **`cage/`** | Generalized barycentric weights (Wachspress / mean value / discrete-harmonic fan). |
| **`opencv/`** | `Subdiv2D` triangulation, `remap` backend — OpenCV stays here, not inside warpers. |
| **root** | `main.cpp` — executable entry only. |

## Include convention

`CMakeLists.txt` adds **each subdirectory** plus the assignment root to **`target_include_directories`**, so sources keep **flat** includes (e.g. `#include "warper.hpp"`, `#include "vec2.hpp"`) without path prefixes. Prefer **unique basenames** across folders when adding new files.

## Dependency sketch

```mermaid
flowchart TB
  subgraph app [app]
    WarpApp
  end
  subgraph warpers [warpers]
    IWarper
    IdwWarper
    RbfWarper
  end
  subgraph core [core]
    Vec2
    ControlPair
    DenseSolve
  end
  subgraph raster [raster]
    ImageSampler
    ScanlineRaster
  end
  subgraph mesh [mesh]
    MeshWarp
  end
  subgraph cage [cage]
    GenBary
  end
  subgraph ocv [opencv]
    TriangulationOpenCV
    OpenCVBackend
  end
  WarpApp --> IWarper
  WarpApp --> MeshWarp
  WarpApp --> GenBary
  WarpApp --> TriangulationOpenCV
  WarpApp --> OpenCVBackend
  IdwWarper --> IWarper
  RbfWarper --> IWarper
  RbfWarper --> DenseSolve
  MeshWarp --> IWarper
  MeshWarp --> ScanlineRaster
  MeshWarp --> ImageSampler
  GenBary --> ScanlineRaster
  IWarper --> ControlPair
  ControlPair --> Vec2
```

## Build

From `framework_2d/`:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target image_warping_02
./build/image_warping_02
```

Requires **OpenCV** (`core`, `imgproc`) — see root `framework_2d` README / course handout for install hints.

## Handout / report

Spec and written report live under **`homeworks/02_image_warping/`** in the repo root (not this folder).
