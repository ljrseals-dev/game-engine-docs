# Repository Inventory — Civil Rights Platform Baseline

**Repository:** `ljrseals-dev/game-engine-docs`  
**Audited ref:** `main` at `93482b5dbacb815226688f6ad1461974cc40ca5c`  
**Audit branch:** `feature/civil-rights-accountability-audit`  
**Review date:** 2026-12-13  
**Status:** PARTIAL — remote GitHub inspection; complete local checkout inventory NOT RUN.

## Scope and evidence limits

The GitHub connector was used to inspect the root listing, primary build and agent-contract files, selected documentation, module directory listings, selected public headers and implementation files, test registration, and workflow directory listing. It does not provide a repository-wide local checkout, filesystem scan, or executable environment in this session. Accordingly, this document is a traceable baseline, not a claim that every file, nested directory, dependency, or code path has been inspected. Full inventory and local verification remain UNVERIFIED.

## Root entries observed

- `.github/`
- `AGENTS.md`
- `CMakeLists.txt`
- `CMakePresets.json`
- `LICENSE`
- `README.md`
- `cmake/`
- `docs/`
- `engine-assets/`
- `engine-core/`
- `engine-ecs/`
- `engine-editor/`
- `engine-physics/`
- `engine-renderer/`
- `engine-rhi/`
- `engine-sprites/`
- `engines_addon/`
- `llms.txt`
- `samples/`
- `tests/`

The root listing is the GitHub directory response observed during this review. The `engines_addon/` subtree and all nested files have not yet been inventoried.

## Existing project structure and observed purpose

| Path | Observed responsibility | Status |
|---|---|---|
| `engine-core/` | Math, allocators, job system, fixed-step clock | PARTIALLY_VERIFIED |
| `engine-ecs/` | Generational entities, sparse-set components, transforms | PARTIALLY_VERIFIED |
| `engine-rhi/` | Resource and command APIs with deterministic Null backend | PARTIALLY_VERIFIED |
| `engine-renderer/` | Camera, render graph, headless RHI submission | PARTIALLY_VERIFIED |
| `engine-physics/` | AABB/BVH broad-phase and basic integration | PARTIALLY_VERIFIED |
| `engine-assets/` | Mesh validation and versioned binary serialization | PARTIALLY_VERIFIED |
| `engine-editor/` | Editor state model and profiler aggregation | PARTIALLY_VERIFIED |
| `engine-sprites/` | CPU sprite textures, palette, animation, compositing and bake | PARTIALLY_VERIFIED |
| `tests/` | CTest executables for math, allocator, ECS, modules and sprites | PARTIALLY_VERIFIED |
| `samples/` | Headless smoke and scene integration programs | PARTIALLY_VERIFIED |
| `cmake/` | Compiler warnings, options, sanitizer configuration | DIRECTORY_OBSERVED |
| `docs/` | Architecture, build, heuristics, status, scene and sprite docs | PARTIALLY_VERIFIED |
| `.github/workflows/` | Engine build and README validation workflows | DIRECTORY_OBSERVED |
| `engines_addon/` | Not inspected | UNVERIFIED |

## Baseline build and test registration

Top-level CMake uses C++20, extensions disabled, and adds eight engine module targets. Tests and samples are controlled by options defaulting ON. CTest registers five executables: math, allocator, ECS, modules, and sprites. Presets define Debug, Debug with ASan/UBSan, and Release.

**Build/test execution in this review:** NOT RUN. The GitHub connector reads repository content but does not provide a local source checkout/build runtime. Historical CI evidence documented in `docs/IMPLEMENTATION_STATUS.md` is tied to earlier commit `e7b81faa1d32cbe127580a19a8417ffe9ac61cdb`, not this audited head.

## Required completion work

1. Obtain a complete checkout or complete recursive Git tree.
2. Enumerate every tracked file and nested directory, including `engines_addon/`, workflow files, and all module sources.
3. Inspect all public headers, implementation files, module CMake files, test sources, samples, and configuration scripts.
4. Search all tracked text for TODO/FIXME/stub/mock/placeholder markers and suspicious network/dependency declarations; code-search queries returned no results, but the search index did not establish a complete negative finding.
5. Run clean Debug, sanitizer, and Release builds plus CTest and capture exact outputs.
6. Update this inventory with exact counts and per-file findings before Milestone A is marked VERIFIED.
