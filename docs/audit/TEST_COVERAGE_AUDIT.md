# Test Coverage Audit — Civil Rights Platform Baseline

**Audited ref:** `main@93482b5dbacb815226688f6ad1461974cc40ca5c`  
**Status:** PARTIAL — test registration inspected; test source and execution review incomplete.

## Existing test inventory observed

The root test CMake file registers five CTest executables:

| CTest target | Source | Linked modules | Coverage purpose |
|---|---|---|---|
| `engine_test_math` | `tests/test_math.cpp` | core, ECS, options | Math behavior |
| `engine_test_allocator` | `tests/test_allocator.cpp` | core, ECS, options | Allocator behavior |
| `engine_test_ecs` | `tests/test_ecs.cpp` | core, ECS, options | Entity/component behavior |
| `engine_test_modules` | `tests/test_modules.cpp` | core, ECS, RHI, renderer, physics, assets, editor, options | Cross-module integration |
| `engine_test_sprites` | `tests/test_sprites.cpp` | sprites, options | Sprite behavior |

The samples CMake listing includes a headless smoke program and a scene integration program. The repository documentation describes a 120-frame headless integration scene with CSV diagnostics. Sample code and exact CI workflow commands were not fully inspected in this pass.

## Existing CI claims

`docs/IMPLEMENTATION_STATUS.md` records historical workflow run IDs `47223149910` and `47223149845` on commit `e7b81faa1d32cbe127580a19a8417ffe9ac61cdb`. Those historical results are not evidence of a passing build at current audited head `93482b5dbacb815226688f6ad1461974cc40ca5c`.

## Civil-rights test coverage

All civil-rights application tests are NOT IMPLEMENTED. Required future test suites include:

- Domain model validation and relationship integrity.
- SQLite/database schema and migration tests, if SQLite is selected.
- SHA-256 known-answer tests and immutable original-file handling.
- Chain-of-custody append, ordering, tamper detection, and failure-path tests.
- Timezone, approximate time, conflicting chronology, and partial-order tests.
- Citation syntax, official source resolution, pinpoint and status freshness checks.
- Authorization, least-privilege, case isolation, export redaction, and revocation.
- FOIA/state request lifecycle and deadline calculation.
- Report rendering and provenance links across PDF, HTML, Markdown, JSON, and CSV.
- Backup restore, retention, legal hold, and deletion policy tests.
- AI prompt-injection isolation, source attribution, and human-finalization gates if AI is enabled.

## Execution status

Configure, build, CTest, sanitizer tests, coverage instrumentation, security tests, and recovery tests: **NOT RUN** in this session. The GitHub source connector does not provide a local checkout/build runner. Do not infer current test pass status from README text or historical CI.

## Acceptance gap

No coverage percentage is claimed. Milestone A cannot be marked VERIFIED until test sources and workflows are reviewed and the clean-checkout build/test commands are executed with exact output captured.


## Civil-rights CLI test coverage (new subproject)

The separate `civil-rights/tests/` suite currently contains 19 standard-library unittest cases covering case/incident creation, exact/approximate/unknown time validation, timezone requirements, evidence acquisition and SHA-256 verification, modified evidence detection, symlink rejection, path-escape rejection, custody append-only behavior and tamper detection, rights-issue evidence relationships, court-status source/review gates, public-records request/response lifecycle, SQLite schema version, POSIX workspace permission guard, and legal authority search/list commands. The Python 3.11/3.12/3.13 workflow is configured. The latest branch-head run is still pending; prior 7-test success on Python 3.12/3.13 predates the expanded suite.

No test coverage percentage is claimed. Encryption, RBAC, witness confidentiality, backups, retention, legal citations/subsequent treatment, report redaction, and AI safety tests are not implemented because those features are not implemented.
