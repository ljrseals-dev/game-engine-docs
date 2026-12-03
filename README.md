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

---

## Proposed Forma Offline Asset Integration

**Status: proposal only — not implemented or linked into the engine build.**

Forma remains an independent, optional geometry-authoring and asset-preparation tool. The C++20 engine does not depend on Forma at runtime, and Forma is not a replacement for the engine's renderer, ECS, physics runtime, or graphics abstraction.

### Intended boundary

The proposed workflow is an offline handoff:

1. Create or modify geometry using Forma's headless B-rep / mesh-modeling capabilities.
2. Validate and prepare the resulting geometry outside the game runtime.
3. Export an interchange asset using a format supported by the selected Forma export path.
4. Feed the exported asset into a future `engine-assets` importer/cooker.
5. Load the engine's own cooked runtime representation without requiring Rust, Forma, its CLI, MCP service, or WASM wrapper in the shipped game.

Potential interchange formats identified for evaluation include glTF, OBJ, STL, STEP, and 3MF. Actual format support, fidelity, metadata preservation, and licensing must be verified against the selected Forma version before an importer or production workflow is committed.

### Responsibilities

| Area | Forma (optional offline tool) | Engine workspace |
|---|---|---|
| B-rep / procedural geometry authoring | Candidate responsibility | Consumes exported assets |
| Mesh preparation and export | Candidate responsibility | Validates and cooks supported inputs |
| Runtime entity/component state | Not in scope | engine-ecs |
| GPU resources, swapchains, rendering | Not in scope | engine-rhi / engine-renderer |
| Runtime collision queries and dynamics | Not assumed | engine-physics |
| Runtime asset lifetime and streaming | Not assumed | engine-assets |

### Integration constraints

- Keep Forma out of the engine's required CMake dependency graph.
- Do not vendor or copy Forma source into this repository without a separate license and provenance review.
- Treat exported files as untrusted input: validate sizes, indices, topology assumptions, numeric finiteness, and format bounds before cooking.
- Preserve source-asset provenance and record the exporter/tool version in generated asset metadata when the pipeline is implemented.
- Keep the asset pipeline deterministic and usable offline.
- Do not claim format compatibility until fixtures from the selected Forma release pass importer and round-trip tests.

### Acceptance gate for a future implementation

A later feature must provide reproducible sample assets, documented exporter versions and commands, importer validation tests, malformed-input tests, and evidence that the resulting cooked assets load without Forma present. Until those gates pass, this section documents an architectural option only; no Forma integration is claimed.
