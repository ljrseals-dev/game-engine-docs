# Engine Workspace

Production-grade, modular, zero-telemetry 3D game engine workspace for systems-level developers.

**Language:** C++20  
**Build:** CMake 3.20+  
**Design:** Data-oriented, cache-friendly, strict warnings + sanitizers

## Phase Status

| Phase | Description                                      | Status   |
|-------|--------------------------------------------------|----------|
| 1     | Repository audit & refactoring plan              | Complete |
| 2     | Core Math, Memory & ECS Foundation               | Complete (this tree) |
| 3     | RHI, Windowing & First 3D Triangle / Mesh        | Pending  |
| 4     | Render Graph, Lighting & Spatial Culling         | Pending  |
| 5     | Asset Pipeline & Editor Workspace                | Pending  |

## Quick Start

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
ctest --output-on-failure
```

Optional sanitizers:

```bash
cmake .. -DENGINE_ENABLE_ASAN=ON -DENGINE_ENABLE_UBSAN=ON
```

## Module Overview

- **engine-core** – SIMD math (RH, depth [0,1]), linear/pool/ring allocators, job system, fixed-timestep clock
- **engine-ecs** – Sparse-set ECS, generational entities, Local/World transform hierarchy
- **engine-rhi** – Thin graphics API abstraction (Phase 3)
- **engine-renderer** – Render Graph + PBR (Phase 4)
- **engine-physics** – Spatial + dynamics hooks (Phase 4)
- **engine-assets** – Offline cooker + streaming (Phase 5)
- **engine-editor** – Viewport, gizmos, inspector, profiler (Phase 5)

## Forma Relationship

The original `wrong-nebula/forma` repository is a pure-Rust headless B-rep modeling engine for AI agents. It is **not** used as the foundation. Its mesh kernel / export capabilities may be integrated later solely as an optional offline asset tool. See `docs/ARCHITECTURE.md` for the full audit.

## License

To be decided by the project owner. All code in this tree is original work created for the engine workspace.
