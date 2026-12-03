# Engine Workspace

A modular C++20 game-engine foundation with a headless, deterministic development path. The repository currently builds core engine modules and a Null rendering backend; it is not yet a complete desktop or GPU-rendering engine.

**Project version:** 0.1.0  
**Language:** C++20  
**Build system:** CMake 3.20+ (CMake Presets require 3.21+)  
**Primary workflow:** GCC/Clang, CTest, optional AddressSanitizer and UndefinedBehaviorSanitizer  
**Runtime posture:** headless-capable; no telemetry subsystem is included

## Current implementation status

| Module | Current implementation | Boundary |
|---|---|---|
| `engine-core` | Math, linear/pool/ring allocators, worker job system, fixed-step clock | Core foundation |
| `engine-ecs` | Generational entities, sparse-set component storage, transform hierarchy/propagation | ECS foundation |
| `engine-rhi` | Resource descriptions, host-visible buffers/textures, command recording, swapchain state, device API, deterministic Null backend | Null backend only; no native GPU backend |
| `engine-renderer` | Camera matrices, dependency-ordered render graph, frame recording and RHI submission | Headless submission; no visible rendering |
| `engine-physics` | AABB overlap/ray tests, median-split BVH broad-phase queries, basic force/velocity integration | No full collision solver |
| `engine-assets` | Validated mesh data and versioned, checksummed little-endian binary mesh serialization | No glTF/OBJ/other interchange importer |
| `engine-editor` | Panel state, generational entity selection, profiler sample aggregation | State/model layer; no graphical editor UI |

These modules are compiled targets, not merely roadmap labels. The repository also includes independent CTest executables and a headless smoke sample.

## Build and test

### Recommended: CMake Presets

CMake 3.21 or newer is required for the checked-in presets. With Ninja installed:

```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

The other supported presets are:

| Preset | Purpose |
|---|---|
| `debug` | Debug build, tests and headless sample enabled |
| `debug-sanitized` | Debug build with AddressSanitizer and UndefinedBehaviorSanitizer |
| `release` | Optimized Release build, tests and headless sample enabled |

Run the same configure/build/test sequence with `debug-sanitized` and `release` as the preset name.

### Direct CMake configuration

For CMake 3.20 or newer, configure without presets:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Enable sanitizers through the project options when using a compatible compiler:

```sh
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug \
  -DENGINE_ENABLE_ASAN=ON -DENGINE_ENABLE_UBSAN=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure
```

Useful options:

- `ENGINE_BUILD_TESTS` (default: `ON`)
- `ENGINE_BUILD_SAMPLES` (default: `ON`)
- `ENGINE_ENABLE_ASAN` (default: `OFF`)
- `ENGINE_ENABLE_UBSAN` (default: `OFF`)
- `ENGINE_ENABLE_TSAN` (default: `OFF`)

See [Build Configuration](docs/BUILD_CONFIGURATION.md) for the preset workflow and [Implementation Status](docs/IMPLEMENTATION_STATUS.md) for verification evidence and limitations.

## CI

The GitHub Actions engine workflow exercises Debug, Debug + ASan/UBSan, and Release configurations. Each configuration configures, builds, and runs CTest. A separate README validation workflow checks the documentation/build instructions.

The main-branch verification recorded in [Implementation Status](docs/IMPLEMENTATION_STATUS.md) passed all three engine configurations and the README validation workflow. CI results are tied to the recorded commit and should not be interpreted as proof of features outside the implemented scope.

## Proposed Forma Offline Asset Integration

The original `wrong-nebula/forma` repository is a separate Rust-based, headless B-rep modeling project. It is not the foundation of this C++ engine and is not a runtime or build dependency.

**Status: proposal only — not implemented or linked into the engine build.** Forma remains an independent, optional geometry-authoring and asset-preparation tool. The C++20 engine does not depend on Forma at runtime, and Forma is not a replacement for the engine's renderer, ECS, physics runtime, or graphics abstraction.

The proposed workflow is an offline handoff: author geometry in Forma, validate and export it using a format supported by the selected Forma release, then pass that asset to a future `engine-assets` importer/cooker. This would happen outside the game runtime and without requiring Rust, Forma, its CLI, MCP service, or WASM wrapper in the shipped game. No Forma source is vendored, no integration is linked into CMake, and no interchange-format compatibility is claimed.

Keep Forma outside the required CMake dependency graph. Before implementing this optional path, verify the selected Forma version's actual export capabilities and licensing, then add reproducible sample assets, documented exporter versions and commands, importer validation, malformed-input tests, and evidence that cooked assets load without Forma installed.

## Current limitations and next engineering gates

This repository is a **headless engine foundation**, not a completed desktop-rendering game engine. In particular:

- Only `Backend::Null` is available. Vulkan, Direct3D 12, Metal, and WebGPU backends are not implemented.
- There is no OS window creation, native presentation surface, GPU execution, visible triangle, shader pipeline, PBR lighting, cascaded shadows, or GPU culling.
- The renderer records/submits through the Null RHI path; it does not display graphics.
- The asset module serializes the engine's own binary mesh representation; glTF and other interchange importers/exporters are not implemented.
- The editor is a state/model layer, not a dockable graphical application. Scene serialization and live code hot reload are not implemented.
- Physics provides broad-phase spatial queries and basic integration, not a full collision solver or production rigid-body simulation.

The next substantial engineering gates are a real platform/windowing layer, at least one native graphics backend with an end-to-end rendered frame, asset interchange import with hostile-input coverage, and deeper physics/editor implementations. These should be marked complete only after implementation and repeatable tests demonstrate them.

## Project documentation

- [Architecture and repository audit](docs/ARCHITECTURE.md)
- [Build configuration](docs/BUILD_CONFIGURATION.md)
- [Implementation and verification status](docs/IMPLEMENTATION_STATUS.md)

## License

The project license is not yet declared. Do not assume that a license has been granted until the repository owner adds and confirms a license file.
