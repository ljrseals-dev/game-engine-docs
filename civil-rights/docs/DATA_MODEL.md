# Initial Data Model

The first local CLI stores data in SQLite.

- **Case:** organizational container with a unique UUID, title, jurisdiction label, status, and creation time.
- **Incident:** one reported event linked to a case; may have an exact, approximate, or unknown time. Source classification identifies whether the record is a reporting-party account, witness statement, documentary record, inference, analyst interpretation, or judicial finding.
- **Evidence:** immutable acquisition record linking the case and optional incident to a content-addressed copy, original filename, byte size, SHA-256 digest, receipt time, source description, acquisition method, custodian, authentication/corroboration states, and limitations.
- **Custody event:** append-only event for an evidence item, linked by a per-item SHA-256 hash chain.
- **Audit event:** append-only workspace event, linked by a global SHA-256 hash chain.

The model intentionally does not include a person-guilt or liability field. A source classification of JUDICIAL_FINDING is a record classification only; it must link to the actual decision in a later source/citation subsystem before it can be described as a judicial finding.

## Timestamp rules

Unknown times are stored as SQL NULL. Exact and approximate times require an ISO-8601 string and preserve the supplied timezone offset. A timezone label can be stored separately. Approximate times are never silently converted to exact times. Ordering by timestamp is a convenience, not proof that close or conflicting events occurred in that order.

## Future schema work

Witness/contact privacy scopes, agency records, statutes, cases/citations, legal issue worksheets, public-record requests, event-source links, report versioning, access grants, retention/hold records, and migrations remain future work. Schema changes must use versioned migrations rather than ad hoc table edits.
