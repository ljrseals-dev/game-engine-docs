# Security and Evidence Limitations

## Threat model boundary

The initial CLI is a single-user local application. It assumes the operator controls the host and workspace. It does not provide a secure multi-user boundary and must not be exposed as a network service.

## Current safeguards

- SQLite foreign-key enforcement and parameterized statements.
- On POSIX, existing workspace directories with group/other permissions are rejected; database file and evidence directories are restricted where supported.
- Content-addressed storage for acquired originals.
- SHA-256 computed while copying source bytes.
- Symlink and non-regular-file source rejection.
- Temporary-file write followed by flush/fsync and atomic rename.
- Read-only file mode where supported.
- Immutable acquisition metadata and append-only custody/audit tables enforced by SQLite triggers.
- Hash-linked custody and global audit events.
- Explicit warning that hashes do not prove pre-acquisition authenticity.

## Known limitations / not implemented

- No encryption at rest; SQLite and evidence bytes are plaintext.
- No authenticated user identity; `--actor` is an operator-supplied label.
- No role-based access control or case-level permission enforcement.
- Public-records request history is hash-linked, but no multi-user access restriction exists for it.
- No authenticated transport; application is local-only.
- No independent trusted timestamping or digital signatures.
- A privileged local administrator can replace files, alter the database schema, drop triggers, and recompute hashes.
- Read-only permissions are not WORM storage and do not prevent a privileged user from changing files.
- No secure deletion, legal hold, retention schedule, backup encryption, or restore verification.
- No malware scanning or sandboxed document parsing; the first slice does not parse uploaded content.
- No redaction engine; exports must be treated as sensitive and manually reviewed.

## Operational guidance

Use a dedicated OS account, encrypted full-disk storage, restrictive workspace and backup permissions, offline backups, and a documented retention/legal-hold process. Do not store sensitive medical records, protected witness identities, minors' information, or other confidential data until a reviewed access-control and encryption design exists. Do not distribute raw case exports without a human privacy/redaction review.
