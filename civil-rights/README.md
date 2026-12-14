# Civil Rights Accountability CLI

A local-first, evidence-centered command-line foundation for organizing reported incidents and preserving digital files with provenance records. This application is intentionally separate from the C++ game-engine runtime.

**Important:** this software is a documentation and research aid, not a law firm, attorney, investigator, evidence authenticator, or adjudicator. It does not decide whether a constitutional right was violated or whether a person is guilty or liable. Records remain allegations or source material unless a competent authority makes a finding.

## Requirements

- Python 3.11 or newer.
- No third-party runtime dependencies.
- Local filesystem and SQLite (included with Python).

## Install / run

From this directory:

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -e .
rightsctl --root ./private-workspace init
```

Alternatively run without installation:

```sh
PYTHONPATH=. python -m rightsctl --root ./private-workspace init
```

Restrict workspace permissions. The workspace is **not encrypted**. Do not place sensitive witness, medical, juvenile, or confidential records in it unless you have independently secured the host, backups, and exports.

## CLI

```sh
rightsctl --root ./private-workspace case create --title "Fictional case A" --jurisdiction "Federal / example"
rightsctl --root ./private-workspace case list
rightsctl --root ./private-workspace incident add --case-id CASE_UUID --description "Reported event" --time-precision UNKNOWN
rightsctl --root ./private-workspace evidence ingest --case-id CASE_UUID --file ./source.pdf --source "Received from reporting party" --method "Direct user-provided copy" --custodian "Local operator"
rightsctl --root ./private-workspace evidence verify --evidence-id EVIDENCE_UUID
rightsctl --root ./private-workspace evidence custody add --evidence-id EVIDENCE_UUID --action ACCESSED --details "Reviewed by authorized operator"
rightsctl --root ./private-workspace issue add --case-id CASE_UUID --right "Fourth Amendment" --legal-test "Identify seizure and controlling reasonableness test" --classification INSUFFICIENT_INFORMATION --missing-information "Missing body-camera source"
rightsctl --root ./private-workspace issue list --case-id CASE_UUID
rightsctl --root ./private-workspace records request add --case-id CASE_UUID --agency "Example Agency" --request-date 2026-01-10 --subject "Policy records" --legal-basis "FOIA or applicable state law" --scope "Request scope" --response-deadline 2026-02-10
rightsctl --root ./private-workspace records event add --request-id REQUEST_UUID --event-type ACKNOWLEDGED --event-date 2026-01-12 --details "Acknowledgement received"
rightsctl --root ./private-workspace records request list --case-id CASE_UUID
rightsctl --root ./private-workspace law list
rightsctl --root ./private-workspace law search --query Monell
rightsctl --root ./private-workspace timeline show --case-id CASE_UUID
rightsctl --root ./private-workspace report export-json --case-id CASE_UUID --output ./case-export.json
rightsctl --root ./private-workspace audit verify
```

Set `RIGHTSCTL_ACTOR` or pass `--actor` to identify the operator recorded in the local audit/custody log. The default `local-user` is not a verified identity.

## Evidence handling model

- Ingestion opens the source without following symlinks where the platform supports `O_NOFOLLOW`, checks that the opened file is regular, copies source bytes into a content-addressed originals directory, and computes SHA-256 over the bytes actually copied.
- The source file is not intentionally modified.
- Stored copies are marked read-only where supported; filesystem permissions are not cryptographic immutability.
- Evidence acquisition metadata is immutable through SQLite triggers; custody and audit events are append-only within the database.
- Acquisition, verification, access, transfer, copy, and working-copy annotation events can be recorded in per-evidence hash chains; workspace actions also use a global hash chain. These detect ordinary record alteration but do not prevent a privileged host/database administrator from rewriting the entire database and recomputing hashes.
- SHA-256 establishes byte equality to the acquired copy at verification time. It does **not** prove who created the source, whether it was authentic before acquisition, or whether the acquisition account is truthful.
- The acquisition routine rejects symlink sources and detects size/mtime changes during copying, but this is not a forensic write blocker or certified acquisition process.

## Current scope

Implemented in this first vertical slice: local workspace initialization, case creation/listing, incident recording with exact/approximate/unknown time precision, evidence copy and SHA-256, custody/access events and hash chains, evidence verification, basic chronological ledger, evidence-linked rights-issue worksheets with supporting and contradictory sources, required source references for user-entered court-status classifications, public-records request and response-event tracking with appeal/redaction/exemption fields, JSON case export, and unit tests.

Not implemented: encryption at rest, multi-user RBAC, secure remote access, witness confidentiality controls, legal hold/retention, secure deletion, witness records, agency policy/pattern analysis, automated case-law subsequent-treatment verification, attorney-reviewed legal analysis, PDF/HTML/CSV exports, AI features, external timestamping, signed custody attestations, or production deployment hardening. The legal statute and case-law JSON files are source/citation registers, not a completed legal research engine.

## Tests

```sh
python -m unittest discover -s tests -v
```

The current suite contains 19 unit/CLI tests. On POSIX, initialization refuses an existing workspace directory that grants group/other permissions; restrict it (for example, `chmod 700 ./private-workspace`) before initialization. The GitHub Actions matrix runs Python 3.11, 3.12, and 3.13. Editable package installation uses the PEP 517 setuptools build backend declared in `pyproject.toml`; for a source-only/offline run, use the `PYTHONPATH=.` invocation above instead of installing the package.

The fictional-only training fixture is at `demo/fictional-case.json`. It is a static sample and is not automatically loaded into a live workspace.

All tests must be run before describing the implementation as verified. The GitHub workflow added for this subtree runs the suite on pushes and pull requests.
