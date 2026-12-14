# Source Code Audit — Civil Rights Platform Baseline

**Audited ref:** `main@93482b5dbacb815226688f6ad1461974cc40ca5c`  
**Tracked source inventory:** all 59 text files retrieved; one binary ZIP pending extraction review.  
**Status:** STATIC REVIEW COMPLETE FOR TEXT FILES; BUILD/RUNTIME AND ARCHIVE REVIEW PENDING.

## Method

The recursive Git tree was enumerated (60 tracked files). All 59 UTF-8 text files were fetched at the baseline ref. Each was scanned for TODO, FIXME, stub, placeholder, mock, URL/network, shell/process-launch, and selected dependency markers. Build, module, test, and sample files were read; selected implementation bodies were reviewed directly. This is not a formal static-analysis-tool run and does not establish the absence of all vulnerabilities.

## Static scan result

- No unfinished-code markers were found in implementation, test, build, or sample source.
- Matches for TODO/stub/placeholder wording occur only in the repository's hardening contract and documentation describing prohibited or historically fixed placeholders.
- No HTTP(S) URL, socket/curl/wget use, or direct shell/process-launch call was found in the text-source scan.
- No `FetchContent` or `find_package` declaration was found in the reviewed CMake files.
- The binary archive `engines_addon/engine-cinema-module-only.zip` is excluded from this scan pending CI extraction and content inspection.

## Reviewed implementation observations

### Core allocator and job system

The linear allocator aligns allocations using the backing address and rejects invalid/non-power-of-two alignment. The pool allocator tracks allocated slots and protects against duplicate release. The worker job system owns shared task state, coordinates pending work atomically, and captures callback exceptions for propagation. Detailed concurrency stress and sanitizer behavior still require current-head CI.

### Fixed-step clock

`Clock` accepts arbitrary `fixed_dt` and `max_frame_time` values without constructor validation. A zero or non-finite `fixed_dt` can make `should_simulate`/ `alpha` behavior invalid; a negative or non-finite frame clamp can also produce nonsensical accumulator behavior. No dedicated clock test is registered. This is a concrete hardening candidate, not yet patched.

### ECS registry

`ComponentPool::emplace` updates sparse/dense bookkeeping before all vector operations complete; an allocation or component-construction exception can leave the pool inconsistent. This deserves exception-safety correction and regression tests. `Registry::emplace` and `get` rely on assertions for invalid handles/missing components; release builds therefore need a documented precondition or checked error-returning API. These are confirmed design limitations, not evidence of an exploit in ordinary tested use.

### Mesh asset serialization

The parser checks magic, version, exact payload size, checksum, indices, and finite vertex fields before replacing the destination mesh with a validated candidate. The checksum is FNV-style and non-cryptographic; it is appropriate only as accidental-corruption detection, not evidence integrity or authenticity. `read_mesh` allocates a vector equal to the file size without a configured upper bound, which creates a resource-exhaustion risk for untrusted large files. `write_mesh` writes directly to the destination with truncation rather than an atomic temporary-file replacement. This is an engine asset concern and does not serve as the civil-rights evidence store.

### RHI, renderer, physics, editor, sprites

The RHI reports only the Null backend as available; no native GPU implementation was observed. Renderer pass compilation uses explicit dependencies/resource ordering and rejects cycles. Physics exposes AABB tests, BVH broad-phase query/raycast, and basic integration rather than a full solver. The editor is a state/profiler model, not a GUI. The sprite module implements CPU RGBA/Indexed4 textures, palette/animation and compositing; it is not a GPU renderer.

## Test source review

Five standalone test executables cover math, allocator, ECS, modules, and sprites. The sample integration executable is also registered as a CTest when tests are enabled. The source tests use assertions, and CMake explicitly undefines NDEBUG for test targets in Release. The test set does not include dedicated Clock tests or adversarial large-file asset parser limits.

## Existing project code versus civil-rights project

No civil-rights application code existed at the baseline. The new Python application is isolated under `civil-rights/` and uses Python's standard library, SQLite, and hashlib. It does not link to or alter the C++ engine modules.

## Remaining verification

- Current branch Debug, ASan/UBSan, Release: CI pending.
- Civil-rights Python 3.11–3.13 tests: CI pending latest branch head.
- Archived cinema add-on extraction and source/dependency/license review: CI pending.
- No manual test, build, or security test is claimed unless recorded by a completed workflow run.
