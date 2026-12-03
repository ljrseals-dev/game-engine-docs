# AGENTS.md – Offline LLM / Coding-Agent Guide

This repository is a **production-grade C++20 3D game engine workspace**.  
It is deliberately structured so that offline large language models and coding agents can continue development without network access or prior conversation history.

## 1. Quick Orientation (read this first)

| File / Dir              | Purpose |
|-------------------------|---------|
| `docs/ARCHITECTURE.md`  | Phase-1 audit of the original `forma` repo + locked design decisions |
| `README.md`             | Build instructions + phase status table |
| `CMakeLists.txt`        | Top-level build, options, module list |
| `engine-core/`          | Math, allocators, job system, clock (Phase 2 – complete) |
| `engine-ecs/`           | Sparse-set ECS + transform hierarchy (Phase 2 – complete) |
| `engine-rhi/` …         | Later-phase modules (headers only; implement in order) |
| `tests/`                | Unit tests that must keep passing |

**Coordinate system (locked):** Right-handed, Y-up, depth range **[0, 1]**.  
**No telemetry, no online SDKs, no required internet after clone.**

## 2. Hard Rules for Agents

1. **Never introduce stubs or `// TODO`.** Every function you touch must be complete and compilable.
2. **Respect phase gates.** Do not start Phase N+1 until Phase N tests pass and the architecture doc is updated.
3. **Data-oriented first.** Prefer SoA / dense arrays / arena allocation over pointer-chasing hierarchies on the hot path.
4. **Strict warnings.** Code must compile clean under `-Wall -Wextra -Wpedantic` (GCC/Clang) or `/W4` (MSVC).
5. **Zero new heavy dependencies** without explicit justification in `docs/ARCHITECTURE.md`. Prefer header-only or statically linkable libraries.
6. **Keep offline.** All assets, shaders, and docs required for core functionality must live inside the repository.

## 3. How to Continue Development

### Preferred workflow for an offline LLM

```
1. Read docs/ARCHITECTURE.md (especially the phase table and conventions).
2. Read the public headers of the module you are about to touch.
3. Run the existing tests (or reason about them) to understand current contracts.
4. Implement the next phase exactly as described in ARCHITECTURE.md §5.
5. Add or extend unit tests that prove the new behaviour.
6. Update the phase status table in README.md and ARCHITECTURE.md.
```

### Phase map (do not skip)

- **Phase 1** – Audit & plan → DONE
- **Phase 2** – engine-core + engine-ecs + tests → DONE (this tree)
- **Phase 3** – RHI + window/swapchain + first PBR mesh + debug camera
- **Phase 4** – Render Graph + CSM + spatial culling + debug draw
- **Phase 5** – Asset cooker + scene serialization + editor panels

## 4. Key Contracts (so you do not have to reverse-engineer)

### Math (`engine/core/math.hpp`)
- `Mat4` is column-major.
- `Mat4::perspective` produces depth in **[0, 1]** (Vulkan/D3D12/Metal style).
- `Quat::from_axis_angle` + `rotate` follow right-handed rotation.

### Allocators (`engine/core/allocator.hpp`)
- `LinearAllocator` – bump pointer, `reset()` at frame end. Returns `nullptr` on OOM.
- `PoolAllocator<T, N>` – fixed-size, O(1), no heap after construction.
- `RingAllocator` – continuous overwrite for streaming buffers.

### ECS (`engine/ecs/registry.hpp`)
- Entities are generational (`index` + `generation`).
- Component storage is sparse-set (dense arrays for iteration).
- `propagate_transforms(reg)` walks the hierarchy and writes `WorldTransform`.

### Clock (`engine/core/clock.hpp`)
- Fixed timestep with spiral-of-death clamp.
- `alpha()` is the render interpolation factor.

## 5. Adding a New Module or Feature

1. Create `engine-<name>/CMakeLists.txt` and public headers under `include/engine/<name>/`.
2. Link against the correct upstream modules (see dependency graph in ARCHITECTURE.md).
3. Add unit tests under `tests/`.
4. Document the public API contracts in the header and in ARCHITECTURE.md.
5. Never break existing tests.

## 6. Common Offline-LLM Pitfalls to Avoid

- Do **not** assume Vulkan headers or windowing libraries are present until Phase 3 explicitly adds them.
- Do **not** add `std::shared_ptr` or virtual hierarchies on the hot path (transforms, renderables, physics bodies).
- Do **not** change the right-handed / [0,1] depth conventions without updating every dependent matrix function and the architecture doc.
- Prefer explicit `[[nodiscard]]` and `noexcept` where the contract is pure.

## 7. Verification Command (run after every change)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DENGINE_ENABLE_ASAN=ON -DENGINE_ENABLE_UBSAN=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

If the above passes, the change is considered phase-gate clean.
