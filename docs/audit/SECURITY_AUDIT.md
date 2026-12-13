# Security Audit — Civil Rights Platform Baseline

**Audited ref:** `main@93482b5dbacb815226688f6ad1461974cc40ca5c`  
**Status:** PARTIAL — no civil-rights application security boundary exists yet.

## Existing repository security posture

The repository contract requires offline runtime behavior, no telemetry or online SDK dependency, strict input validation for mesh assets, and malformed-input testing. The asset parser validates file magic, format version, payload length, checksum, indices, and finite vertex values before replacing the destination mesh.

The asset checksum is non-cryptographic. It does not establish source identity, chain of custody, authenticity before acquisition, or tamper evidence against a malicious actor. Do not reuse it for civil-rights evidence.

## Civil-rights system security gap

No civil-rights authentication, authorization, database, evidence storage, encryption, retention, audit logging, or report-redaction subsystem was observed. All such capabilities are NOT IMPLEMENTED for this project.

## Threats requiring design before storage implementation

- Unauthorized local or remote access to case files.
- Exposure of witness identity, home/contact information, medical records, or minors' information.
- Modification, replacement, deletion, or truncation of original evidence.
- Misleading chain-of-custody records or editable audit logs.
- Malicious or malformed evidence files and decompression/resource exhaustion.
- Path traversal, symlink substitution, race conditions, and unsafe temporary files.
- Backup leakage, unencrypted copies, stale exports, and incomplete deletion.
- Cross-case authorization mistakes and accidental publication.
- Prompt injection or hostile content in ingested documents if AI is later enabled.
- Fabricated or stale legal citations presented as authoritative.

## Minimum safeguards required by design

1. Separate immutable original bytes from working copies, extracted text, thumbnails, OCR, and annotations.
2. Hash originals with a vetted SHA-256 implementation at acquisition and record the acquisition context and limitations.
3. Use append-only, tamper-evident custody events with authenticated actor identity and trustworthy timestamps; disclose that local hash chains alone do not prevent an administrator from rewriting the entire store.
4. Enforce least privilege at the storage/API boundary, not only in the CLI presentation.
5. Encrypt sensitive data at rest and use authenticated encryption in transit when network access is eventually introduced.
6. Keep secrets out of source control, logs, crash reports, and generated public reports.
7. Use safe path handling, bounded file sizes, atomic writes, and interrupted-upload recovery.
8. Require explicit redaction review before export; keep restricted witness/medical data out of public outputs by default.
9. Document backup, recovery, retention, legal hold, and deletion semantics before claiming secure deletion.
10. Keep AI off by default; treat ingested documents as untrusted data and require human approval for any report.

## Verification

No penetration test, permission test, crypto review, filesystem attack test, backup restore, or data-retention test was run. No security guarantee is made. A full threat model and implementation-specific security review are BLOCKED pending architecture and source implementation.
