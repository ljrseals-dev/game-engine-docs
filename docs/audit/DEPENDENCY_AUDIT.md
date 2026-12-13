# Dependency Audit — Civil Rights Platform Baseline

**Audited ref:** `main@93482b5dbacb815226688f6ad1461974cc40ca5c`  
**Status:** PARTIAL — top-level build reviewed; full dependency inventory NOT VERIFIED.

## Observed build configuration

- CMake minimum version 3.20.
- C++20, required, extensions disabled.
- Internal CMake helpers: `CompilerWarnings.cmake`, `Sanitizers.cmake`, `EngineOptions.cmake`.
- Existing modules are compiled as local static libraries.
- Optional AddressSanitizer, UndefinedBehaviorSanitizer, and ThreadSanitizer flags.
- Ninja-based Debug, sanitized Debug, and Release presets.
- Tests and samples enabled by default.

The directly inspected top-level and selected module CMake files showed no FetchContent declaration or required external package lookup. This is not a complete dependency finding because all module CMake files, workflow scripts, addon subtrees, and source includes have not yet been inspected.

## External runtime/build dependencies

| Dependency | Current finding | Status |
|---|---|---|
| C++ standard library | Used by existing engine code | OBSERVED |
| CMake | Required build system | OBSERVED |
| Ninja | Used by checked-in presets | OBSERVED |
| GCC/Clang/MSVC | Compiler families referenced by warning configuration | DOCUMENTED |
| Third-party libraries | No complete inventory yet | UNVERIFIED |
| Database engine | None observed for civil-rights project | NOT_IMPLEMENTED |
| Crypto library for SHA-256/encryption | None observed for civil-rights project | NOT_IMPLEMENTED |
| PDF/HTML/CSV/JSON export libraries | None observed for civil-rights project | NOT_IMPLEMENTED |
| Authentication provider | None observed for civil-rights project | NOT_IMPLEMENTED |

## Civil-rights dependency policy

Do not add a database, crypto, PDF, HTTP, ORM, or AI SDK until the first CLI/storage design is approved in architecture documentation. For each proposed dependency, record exact version, license, transitive dependencies, provenance, offline availability, update policy, and vulnerability review. Prefer standard-library functionality where it is sufficient, but do not implement cryptography yourself. SHA-256 and encryption must use a vetted implementation with a documented trust boundary.

## Required follow-up

- Enumerate all CMake files and source includes recursively.
- Inspect CI workflow actions and pinned versions.
- Inspect `engines_addon/` and any vendored code.
- Generate an SBOM or equivalent dependency manifest after complete checkout.
- Run license and vulnerability checks in a controlled environment.

No dependency installation or build was performed during this review.
