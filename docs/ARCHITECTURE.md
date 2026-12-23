# Engine Workspace – Architecture and Implementation Contract

**Date:** 2026-12-13  
**Status:** Modular C++20 engine foundation; implementation status is tracked in [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md)  
**Primary language:** C++20 (CMake)  
**Design constraints:** data-oriented, offline-first, no runtime telemetry subsystem (test-scene diagnostics only), deterministic headless development path

## 1. Project Objective and Offline-Agent Hardening

This repository is a modular C++20 3D game-engine workspace deliberately structured so offline LLMs and coding agents can continue engineering work without network access or prior conversation history.

The LLM is an engineering agent operating against explicit repository contracts. It is not a required engine runtime, external geometry service, or substitute for engine subsystems. The hardening model is stored in version-controlled files:

- `llms.txt` provides the machine-readable entry point and reading order.
- `AGENTS.md` defines non-negotiable coding, dependency, offline, and verification rules.
- `docs/HEURISTICS.md` records implementation heuristics and known failure modes.
- Public headers define API contracts; tests prove required behavior.
- This document defines architecture, module dependencies, phase gates, and locked conventions.

### Agent hardening rules

1. Read the index, agent rules, architecture, relevant public headers, and corresponding tests before editing.
2. Never introduce stubs, placeholder implementations, or `// TODO`; every touched function must be complete and compilable.
3. Preserve phase gates: implement, test, and document a phase before advancing.
4. Prefer dense data, SoA, and arena allocation on hot paths; avoid pointer-heavy structures and hidden per-entity allocations.
5. Compile cleanly under strict warnings and use sanitizers where supported.
6. Do not add heavy dependencies without explicit architectural justification.
7. Keep required engine functionality offline; no runtime network calls, telemetry, or online SDK dependency.
8. Preserve the locked right-handed Y-up coordinate system and [0, 1] projection depth range unless a deliberate, fully tested architecture change is approved.

The agent workflow is a development and verification contract. No LLM runtime or model connector is implied by these rules.

## 2. Current Module Boundaries

| Module | Current responsibility | Implemented boundary |
|---|---|---|
| `engine-core` | Math, allocators, worker job system, fixed-step clock | Core foundation |
| `engine-ecs` | Generational entities, sparse-set component storage, transform hierarchy | ECS foundation |
| `engine-rhi` | Resource descriptions, host-visible resources, command recording, device/swapchain API | Deterministic Null backend; no native GPU backend |
| `engine-renderer` | Camera matrices, dependency-ordered render graph, frame recording and RHI submission | Headless submission; no visible rendering |
| `engine-physics` | AABB queries, BVH broad-phase, basic integration, reduced-order snow thermodynamics, water ledger, droplet motion, LOD and Fresnel utility | CPU simulation; not full collision, CFD, multilayer optics, or GPU rendering |
| `engine-assets` | Mesh validation and versioned/checksummed binary mesh serialization | No interchange importer/exporter |
| `engine-editor` | Panel state, entity selection, profiler sample aggregation | State/model layer; no graphical editor UI |
| `engine-sprites` | RGBA/Indexed4 textures, palette cycling, atlas/animation metadata, CPU compositing and lossy Indexed4 character-art baking | CPU reference compositor; no GPU sprite backend |
| `games/marblebound` | Seven-realm native C++ campaign, actor ECS components, tile movement, enemy pursuit, melee, relic progression, guardian gates, local save/load, CPU sprite frame export | Terminal-playable sample using existing engine modules; no native window/GPU presentation |

These are compiled CMake targets. See [IMPLEMENTATION_STATUS.md](IMPLEMENTATION_STATUS.md) for recorded verification evidence and unsupported features. Do not infer GPU, windowing, full physics, asset interchange, or graphical editor capabilities from the existence of a module target.

The headless scene integration test exercises ECS transforms, physics, spatial queries, render-graph execution, editor profiling, and Null RHI submission. The snow subsystem is independently exercised by `engine_test_snow` and `engine_snow_scene`; it does not require or imply visible rendering. See [SNOW_PHYSICS.md](SNOW_PHYSICS.md), `docs/SCENE_INTEGRATION_TEST.md`, and `docs/SPRITE_SYSTEM.md`.

## 3. Dependency Graph

```
engine-core
    |
    +-- engine-ecs
    |      |
    |      +-- engine-renderer <-- engine-rhi
    |      +-- engine-physics
    |             +-- snow physics (same module; no new dependency)
    |      +-- engine-editor
    |
    +-- engine-assets
    |
    +-- samples / tests
```

Dependencies must remain explicit and acyclic. Keep platform-specific and graphics-API dependencies behind the relevant module boundary. Do not add a network-fetched dependency to the required build.

## 4. Build and Quality Contract

- CMake 3.20+ for direct configuration; CMake 3.21+ for checked-in presets.
- C++20, extensions disabled.
- Strict warnings: `-Wall -Wextra -Wpedantic` for GCC/Clang and `/W4` for MSVC.
- Optional ASan, UBSan, and TSAN configurations.
- CTest-based verification; tests are separate executables where test translation units define their own `main()`.
- No required external telemetry SDK, online service, or runtime network access.
- New dependencies require a documented reason, license/provenance review, and reproducible offline build behavior.

## 5. Phase Gates and Current State

| Phase | Scope | Current state |
|---|---|---|
| 1 | Repository audit, design constraints, and build skeleton | Complete |
| 2 | Core math, memory, ECS, and tests | Implemented and verified |
| 3 | RHI and rendering foundation | Null RHI, command recording, headless renderer submission implemented; native windowing, GPU backend, and visible frame remain unimplemented |
| 4 | Render graph and physics foundation | Existing broad-phase/basic integration plus reduced-order snow CPU subsystem and focused tests added; full collision/dynamics, CFD, multilayer optics, and GPU rendering remain unimplemented |
| 5 | Asset and editor foundation | Validated binary mesh serialization and editor state model implemented; interchange import, scene serialization, graphical editor, and hot reload remain unimplemented |
| 6 | Sprite foundation and headless scene integration | CPU sprite compositing, Indexed4 character-art bake, and 120-frame headless integration scene implemented; GPU sprite submission and native presentation remain unimplemented |
| 7 | Native MARBLEBOUND game integration | Seven-realm C++ game sample, CTest coverage, and CPU-rendered PPM output; GCC Debug, Debug + ASan/UBSan, and Release CI passed 10/10 tests on the recorded implementation commit |

Every phase ends with a verification gate. A phase is complete only when implementation, tests, and documentation agree. The snow feature remains pending build and CI verification on its feature branch.

## 6. Coordinate and Depth Conventions (Locked)

- Right-handed coordinate system.
- Y is up.
- View-space Z convention is documented by the math API; do not silently invert handedness.
- Projection depth range is **[0, 1]**.
- Matrices are column-major.
- Any change to these conventions must update dependent math functions, public contracts, tests, and this document together.

## 7. Asset and Input Safety

Engine asset data is untrusted input. Validate file signatures, versions, payload lengths, integer arithmetic, checksums, indices, and floating-point finiteness before accepting data. Parsing must fail closed and must not partially replace a caller's existing valid asset on failure. Add malformed-input and boundary tests for each new format.

## 8. Change Acceptance

A feature is not complete because a header or target exists. Acceptance requires:

1. A complete implementation within the documented module boundary.
2. Public API contracts and error behavior documented.
3. Tests that fail when behavior is broken, including relevant malformed-input and boundary cases.
4. Successful configure, build, and CTest runs in affected configurations.
5. Updated implementation status and agent index where repository facts change.
6. No claim of runtime, platform, graphics, or LLM capability without a working implementation and repeatable evidence.
