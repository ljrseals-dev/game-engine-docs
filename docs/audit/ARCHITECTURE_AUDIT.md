# Architecture Audit — Civil Rights Platform Baseline

**Audited ref:** `main@93482b5dbacb815226688f6ad1461974cc40ca5c`  
**Status:** PARTIALLY_IMPLEMENTED for existing engine; civil-rights architecture NOT IMPLEMENTED.

## Existing architecture

The repository is a modular C++20 engine workspace built by CMake. Its eight top-level engine modules are wired into the existing build:

- `engine-core`
- `engine-ecs`
- `engine-rhi`
- `engine-renderer`
- `engine-physics`
- `engine-assets`
- `engine-editor`
- `engine-sprites`

The documented dependency graph is acyclic and separates core, ECS, RHI, renderer, physics, assets, and editor responsibilities. The renderer currently submits through a deterministic Null RHI; there is no native GPU backend or visible presentation path. The editor is a state/model layer rather than a GUI application.

## Binding repository constraints

`AGENTS.md` and `docs/ARCHITECTURE.md` require:

- C++20 and strict compiler warnings.
- Offline required builds and runtime; no telemetry or online SDKs.
- No stubs, TODO placeholders, or unsupported capability claims.
- No heavy dependencies without explicit architecture, license/provenance, and offline-build review.
- Preserve existing public contracts and phase gates.
- Tests and documentation must accompany behavioral changes.

These constraints are compatible with a separate civil-rights application subtree, provided its dependencies and build targets remain isolated and the existing engine targets continue to build unchanged.

## Recommended separation

Add a standalone project subtree such as `civil-rights/` with its own CMake project boundary and its own CLI/application, domain model, persistence, evidence store, legal-source catalog, report generation, and tests. Do not make legal case records engine ECS entities, do not route evidence through the renderer/assets module, and do not add civil-rights dependencies to the top-level engine's required build. A top-level opt-in build option may be considered only after its interaction with existing CMake presets and CI is documented and tested.

Game-Chatbot and police-enemy are not runtime dependencies for this system. Their previously inspected patterns may inform deterministic validation/report generation and workflow state transitions only; their domain behavior must not be transplanted into legal analysis.

## Status of proposed civil-rights modules

| Module | Status | Reason |
|---|---|---|
| Core case model | NOT_IMPLEMENTED | No civil case schema or application domain model observed |
| Legal statutes and constitutional framework | NOT_IMPLEMENTED | No legal research catalog observed |
| Case-law index | NOT_IMPLEMENTED | No case-law store or citation verifier observed |
| Case/incident management | NOT_IMPLEMENTED | No case-management subsystem observed |
| Evidence store and custody | NOT_IMPLEMENTED | No evidence ingestion or custody ledger observed |
| Timeline/event correlation | NOT_IMPLEMENTED | No incident chronology subsystem observed |
| Rights-impact analysis | NOT_IMPLEMENTED | No legal issue analysis subsystem observed |
| Public-records tracking | NOT_IMPLEMENTED | No FOIA/state request workflow observed |
| Agency accountability | NOT_IMPLEMENTED | No institutional pattern/policy analysis observed |
| Witness management | NOT_IMPLEMENTED | No protected witness subsystem observed |
| Reporting/export | NOT_IMPLEMENTED | No legal report formats or source-linked exports observed |
| Authentication/authorization | NOT_IMPLEMENTED | No civil-rights application identity boundary observed |
| AI-assisted research | NOT_IMPLEMENTED | No runtime model integration observed; AI must remain optional and human-reviewed |

## Architectural blockers and decisions

1. The existing repository is not a web service or database application. Choose a first release as a local-first CLI with a versioned database and explicit export, rather than silently introducing a hosted multi-user service.
2. Evidence files and sensitive witness records require a threat model before persistence is implemented.
3. Encryption-at-rest and RBAC require an actual storage/authentication boundary; they cannot be satisfied by a command-line flag or documentation alone.
4. Legal research content must be versioned, sourced, jurisdiction-aware, and date-stamped; it must not be embedded as unverified prose or AI output.
5. AI functions must be optional adapters and must never mutate source evidence or autonomously finalize findings.
6. The project must distinguish local usability from secure multi-user deployment. No production-security claim is warranted until independently tested.

## Verification

Architecture and project docs were inspected remotely. No clean checkout, dependency graph generation, configure, build, or runtime test was performed in this review. Full architecture verification remains UNVERIFIED.
