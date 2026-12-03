# Engine Workspace – Architecture & Phase-1 Audit

**Date:** 2026-12-03  
**Status:** Phase 1 complete – clean-slate C++20 workspace  
**Primary language:** C++20 (CMake)  
**Zero telemetry / offline-first / data-oriented**

## 1. Forma Audit Summary

**Repository audited:** https://github.com/wrong-nebula/forma (v0.4.4, pure-Rust)

| Aspect | Observation |
|--------|-------------|
| Language | Pure Rust (~1.7 MB native / ~0.8 MB WASM) |
| Purpose | Headless B-rep / polyhedral mesh modeling engine for AI agents |
| Core crates | forma-core (mesh kernel, CSG, BVH, export), forma-lang (Forma-Pipe DSL), CLI / MCP / WASM wrappers |
| Strengths | Fast watertight manifold CSG, BVH, glTF/OBJ/STL/STEP/3MF export, transactional eval |
| Missing for game engine | ECS, RHI, job system, fixed-timestep, real-time PBR/Render-Graph, physics dynamics, editor viewport |

### Classification

| Component | Decision | Rationale |
|-----------|----------|-----------|
| Mesh kernel / BVH / CSG | Keep & Adapt | Offline asset conditioning & collision meshes only |
| Export pipelines (glTF etc.) | Keep & Adapt | Feed new engine-assets cooker |
| Forma-Pipe / MCP / WASM | Deprecate for engine core | Optional offline tool; not runtime |
| CPU 4-view preview renderer | Deprecate / Replace | Incompatible with real-time RHI |
| Remaining crates | Deprecate | Orthogonal to systems-level game engine |

**Mandate compliance:** “Refactor Over Bolt-On” → **new modular C++20 workspace**. Forma may later be integrated solely as an optional offline mesh tool.

## 2. Target Module Boundaries

```
engine-core          Foundation (SIMD math, allocators, job system, clock)
engine-ecs           Archetype / sparse-set ECS + transform hierarchy
engine-rhi           Thin explicit RHI (Vulkan primary)
engine-renderer      Render Graph, PBR, CSM, GPU culling, debug draw
engine-physics       Spatial (BVH/Octree) + rigid-body hooks (Jolt-ready)
engine-assets        Offline cooker + runtime streaming
engine-editor        Dockable viewport, gizmos, inspector, profiler, hot-reload
```

## 3. Dependency Graph

```
engine-core
    ↑
    ├── engine-ecs
    │       ↑
    │       ├── engine-renderer ← engine-rhi
    │       ├── engine-physics
    │       └── engine-editor
    │
    ├── engine-assets
    └── samples / tests / tools
```

## 4. Build System

- CMake 3.20+  
- C++20  
- Strict warnings (`-Wall -Wextra -Wpedantic` / `/W4`)  
- Optional ASan / UBSan / TSAN  
- Zero external telemetry SDKs  
- FetchContent only for carefully chosen, header-only or statically linkable deps (none required for Phase 2 core)

## 5. Phase Gates

- **Phase 1** (this document + tree + CMake skeleton) – COMPLETE  
- **Phase 2** – engine-core + engine-ecs + unit tests (math, allocators, ECS queries)  
- **Phase 3** – RHI + window/swapchain + first PBR triangle/mesh + debug camera  
- **Phase 4** – Render Graph + CSM + spatial culling + debug draw  
- **Phase 5** – Asset pipeline + editor workspace  

Each phase ends with a verification gate before the next begins.

## 6. Coordinate & Depth Conventions (locked)

- Right-handed coordinate system (X right, Y up, Z toward viewer / out of screen for view space)  
- Projection depth range: **[0, 1]** (Vulkan / D3D12 / Metal style; reverse-Z recommended later)  
- All math headers document the convention explicitly.
