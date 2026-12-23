# Engine Workspace

A modular C++20 3D game-engine foundation with a headless, deterministic development path. The repository is deliberately documented so offline LLMs and coding agents can continue engineering work without network access or prior conversation history. The current build includes eight compiled engine modules and a deterministic Null rendering backend; it is not yet a complete desktop or GPU-rendering engine.

- **Project version:** 0.1.0
- **Language:** C++20
- **Build system:** CMake 3.20+ (CMake Presets require 3.21+)
- **Primary workflow:** GCC/Clang, CTest, optional AddressSanitizer and UndefinedBehaviorSanitizer
- **Runtime posture:** headless-capable; no telemetry subsystem or runtime LLM dependency

## Current implementation status

| Module | Current implementation | Boundary |
|---|---|---|
| `engine-core` | Math, linear/pool/ring allocators, worker job system, fixed-step clock | Core foundation |
| `engine-ecs` | Generational entities, sparse-set component storage, transform hierarchy/propagation | ECS foundation |
| `engine-rhi` | Resource descriptions, host-visible buffers/textures, command recording, swapchain state, device API, deterministic Null backend | Null backend only; no native GPU backend |
| `engine-renderer` | Camera matrices, dependency-ordered render graph, frame recording and RHI submission | Headless submission; no visible rendering |
| `engine-physics` | AABB overlap/ray tests, median-split BVH, basic integration, reduced-order snow, volcanic, swamp, crystal and tundra solvers with conservation ledgers and video-facing LOD helpers | CPU reference solvers; not full CFD, geomechanics or a GPU renderer |
| `engine-assets` | Validated mesh data and versioned, checksummed little-endian binary mesh serialization | No glTF/OBJ/other interchange importer |
| `engine-editor` | Panel state, generational entity selection, profiler sample aggregation | State/model layer; no graphical editor UI |
| `engine-sprites` | RGBA and Indexed4 textures, palette cycling, sprite atlases/animation, CPU compositing, lossy character-art baking | CPU reference compositor; no GPU sprite backend |

The modules are compiled targets, not merely roadmap labels. The repository includes independent CTest executables, a 120-frame headless scene integration test, a headless smoke sample, and a reduced-order snow simulation sample. The snow physics test covers water conservation, LOD continuity, melt scaling, Fresnel limits, static-camera NaN checks, no-bake metadata rejection, and the hero-area cap. The environment solver test covers volcanic heat falloff, swamp Tate/Stokes models, crystal Fresnel/birefringence limits, tundra phase-change pressure, per-environment conservation, video LOD and 10,000 static-camera frames.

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

Focused snow verification:

```sh
ctest --test-dir build --output-on-failure -R 'snow|environment_solvers'
./build/samples/engine_snow_scene
```

See [Build Configuration](docs/BUILD_CONFIGURATION.md), [Snow Physics](docs/SNOW_PHYSICS.md), [Reduced-Order Environments and Video Solvers](docs/REDUCED_ORDER_ENVIRONMENTS.md), and [Implementation Status](docs/IMPLEMENTATION_STATUS.md).

## CI

The GitHub Actions engine workflow exercises Debug, Debug + ASan/UBSan, and Release configurations. Each configuration configures, builds, and runs CTest. A separate README validation workflow checks the documentation and offline-agent contract.

The main-branch verification recorded in [Implementation Status](docs/IMPLEMENTATION_STATUS.md) passed all three engine configurations and README validation. CI results are tied to the recorded commit and should not be interpreted as proof of features outside the implemented scope.

## Offline LLM and Coding-Agent Hardening

The LLM is a development agent operating against an explicit repository contract; it is not a required runtime subsystem of the engine. The project keeps the information needed for safe continuation in version-controlled files rather than relying on hidden conversation context or network services.

- [`llms.txt`](llms.txt) is the machine-readable entry index and reading order.
- [`AGENTS.md`](AGENTS.md) defines agent hard rules, module workflow, and verification requirements.
- [`docs/HEURISTICS.md`](docs/HEURISTICS.md) records offline engineering heuristics and failure modes.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) is the source of truth for module boundaries, phase gates, and locked conventions.
- Public headers and tests define the implementation contracts.

The hardening contract requires complete compilable changes, no stubs or TODO placeholders, data-oriented design on hot paths, strict compiler warnings, no unapproved heavy dependencies, offline operation, and tests at each phase gate. Agents must inspect the relevant headers and tests before changing a module, preserve the right-handed Y-up and [0, 1] depth conventions, and update documentation when implementation status changes.

This describes the existing development workflow. It does not claim that a hosted or local LLM runtime, model connector, or automatic code-writing service is shipped in the engine.

## Current limitations and next engineering gates

This repository is a **headless engine foundation**, not a completed desktop-rendering game engine. In particular:

- Only `Backend::Null` is available. Vulkan, Direct3D 12, Metal, and WebGPU backends are not implemented.
- There is no OS window creation, native presentation surface, GPU execution, visible triangle, shader pipeline, PBR lighting, cascaded shadows, or GPU culling.
- The renderer records/submits through the Null RHI path; it does not display graphics.
- The asset module serializes the engine's own binary mesh representation; interchange importers/exporters are not implemented.
- The editor is a state/model layer, not a dockable graphical application. Scene serialization and live code hot reload are not implemented.
- General physics still provides broad-phase spatial queries and basic integration. Snow physics is a reduced-order CPU subsystem, not a full snowpack, fluid, or collision solver.

The next substantial engineering gates are a real platform/windowing layer, at least one native graphics backend with an end-to-end rendered frame, asset interchange import with hostile-input coverage, and deeper physics/editor implementations. Each gate must retain the offline-agent hardening rules and be marked complete only after implementation and repeatable tests demonstrate it.

## Project documentation

- [Architecture and implementation contract](docs/ARCHITECTURE.md)
- [Build configuration](docs/BUILD_CONFIGURATION.md)
- [Implementation and verification status](docs/IMPLEMENTATION_STATUS.md)
- [Reduced-order snow physics](docs/SNOW_PHYSICS.md)
- [Sprite system contracts and bake pipeline](docs/SPRITE_SYSTEM.md)
- [Headless scene integration test](docs/SCENE_INTEGRATION_TEST.md)
- [Offline agent heuristics](docs/HEURISTICS.md)

## License

This project is licensed under the [MIT License](LICENSE).

## MARBLEBOUND — Native C++ game sample

MARBLEBOUND is a native C++ campaign built directly on this repository's engine modules. It is not the former browser/HTML demo and does not require a browser, JavaScript runtime, network connection, or third-party game framework.

Build and launch:

```sh
cmake --preset debug
cmake --build --preset debug --parallel
./build/debug/samples/marblebound
```

Controls: **W/A/S/D** move, **J** attack, **E** use a realm gate, **K** save, **L** load, **H** help, **Q** quit. The campaign has seven realms, eight relics, pursuing enemies, realm guardians, progression gates, health, and a final World Heart victory condition. Save data is written locally to `marblebound.sav`.

The game uses engine ECS entities/components for actors, the CPU physics integration for grid movement, the spatial-index foundation for actor indexing, and `engine-sprites` for actual pixel compositing. To export the current CPU-rendered frame as a PPM image:

```sh
./build/debug/samples/marblebound --render marblebound-frame.ppm
```

**Presentation boundary:** the current engine has no native window or GPU backend. The game is playable through its native terminal interface, and its pixel frame is produced by the engine CPU sprite renderer; this does not claim a desktop window or GPU-rendered presentation.
