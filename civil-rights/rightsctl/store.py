from __future__ import annotations

import hashlib
import json
import os
import shutil
import sqlite3
import stat
import uuid
from contextlib import contextmanager
from typing import Iterator
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


SCHEMA = """
PRAGMA foreign_keys = ON;
CREATE TABLE IF NOT EXISTS cases (
    id TEXT PRIMARY KEY,
    title TEXT NOT NULL CHECK(length(trim(title)) > 0),
    jurisdiction TEXT NOT NULL CHECK(length(trim(jurisdiction)) > 0),
    status TEXT NOT NULL DEFAULT 'OPEN',
    created_at TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS incidents (
    id TEXT PRIMARY KEY,
    case_id TEXT NOT NULL REFERENCES cases(id) ON DELETE RESTRICT,
    occurred_at TEXT,
    time_precision TEXT NOT NULL CHECK(time_precision IN ('EXACT','APPROXIMATE','UNKNOWN')),
    timezone TEXT,
    location TEXT,
    description TEXT NOT NULL CHECK(length(trim(description)) > 0),
    source_classification TEXT NOT NULL DEFAULT 'REPORTING_PARTY_ACCOUNT'
      CHECK(source_classification IN ('DIRECT_OBSERVATION','WITNESS_STATEMENT',
      'DOCUMENTARY_RECORD','HEARSAY','INFERENCE','ANALYST_INTERPRETATION',
      'JUDICIAL_FINDING','REPORTING_PARTY_ACCOUNT','UNKNOWN')),
    created_at TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS evidence (
    id TEXT PRIMARY KEY,
    case_id TEXT NOT NULL REFERENCES cases(id) ON DELETE RESTRICT,
    incident_id TEXT REFERENCES incidents(id) ON DELETE RESTRICT,
    original_filename TEXT NOT NULL,
    stored_path TEXT NOT NULL,
    file_type TEXT NOT NULL,
    size_bytes INTEGER NOT NULL CHECK(size_bytes >= 0),
    sha256 TEXT NOT NULL CHECK(length(sha256) = 64),
    received_at TEXT NOT NULL,
    source_description TEXT NOT NULL,
    acquisition_method TEXT NOT NULL,
    custodian TEXT NOT NULL,
    preservation_status TEXT NOT NULL DEFAULT 'PRESERVED_COPY_HASHED',
    authentication_status TEXT NOT NULL DEFAULT 'NOT_ASSESSED',
    corroboration_status TEXT NOT NULL DEFAULT 'NOT_ASSESSED',
    limitations TEXT NOT NULL DEFAULT '',
    created_at TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS legal_issues (
    id TEXT PRIMARY KEY,
    case_id TEXT NOT NULL REFERENCES cases(id) ON DELETE RESTRICT,
    incident_id TEXT REFERENCES incidents(id) ON DELETE RESTRICT,
    right_potentially_implicated TEXT NOT NULL,
    legal_test TEXT NOT NULL,
    classification TEXT NOT NULL CHECK(classification IN (
      'POSSIBLE_ISSUE','EVIDENCE_SUPPORTS','EVIDENCE_CONTRADICTS',
      'INSUFFICIENT_INFORMATION','LEGAL_REVIEW_REQUIRED',
      'COURT_FOUND_VIOLATION','COURT_REJECTED_CLAIM')),
    adjudication_source TEXT NOT NULL DEFAULT '',
    missing_information TEXT NOT NULL DEFAULT '',
    potential_defenses TEXT NOT NULL DEFAULT '',
    jurisdiction_notes TEXT NOT NULL DEFAULT '',
    attorney_review_required INTEGER NOT NULL DEFAULT 1 CHECK(attorney_review_required IN (0,1)),
    created_at TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS issue_evidence (
    issue_id TEXT NOT NULL REFERENCES legal_issues(id) ON DELETE RESTRICT,
    evidence_id TEXT NOT NULL REFERENCES evidence(id) ON DELETE RESTRICT,
    relationship TEXT NOT NULL CHECK(relationship IN ('SUPPORTS','CONTRADICTS')),
    PRIMARY KEY(issue_id,evidence_id,relationship)
);
CREATE TRIGGER IF NOT EXISTS legal_issues_no_update
BEFORE UPDATE ON legal_issues BEGIN SELECT RAISE(ABORT, 'legal issue records are append-only'); END;
CREATE TRIGGER IF NOT EXISTS legal_issues_no_delete
BEFORE DELETE ON legal_issues BEGIN SELECT RAISE(ABORT, 'legal issue records are append-only'); END;
CREATE TRIGGER IF NOT EXISTS issue_evidence_no_update
BEFORE UPDATE ON issue_evidence BEGIN SELECT RAISE(ABORT, 'issue evidence links are append-only'); END;
CREATE TRIGGER IF NOT EXISTS issue_evidence_no_delete
BEFORE DELETE ON issue_evidence BEGIN SELECT RAISE(ABORT, 'issue evidence links are append-only'); END;
CREATE TABLE IF NOT EXISTS public_records_requests (
    id TEXT PRIMARY KEY,
    case_id TEXT NOT NULL REFERENCES cases(id) ON DELETE RESTRICT,
    agency TEXT NOT NULL,
    request_date TEXT NOT NULL,
    subject TEXT NOT NULL,
    legal_basis TEXT NOT NULL,
    scope TEXT NOT NULL,
    response_deadline TEXT,
    status TEXT NOT NULL DEFAULT 'SUBMITTED',
    created_at TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS public_records_events (
    id TEXT PRIMARY KEY,
    request_id TEXT NOT NULL REFERENCES public_records_requests(id) ON DELETE RESTRICT,
    event_type TEXT NOT NULL,
    event_date TEXT NOT NULL,
    details TEXT NOT NULL DEFAULT '',
    redactions TEXT NOT NULL DEFAULT '',
    exemptions TEXT NOT NULL DEFAULT '',
    appeal_status TEXT NOT NULL DEFAULT 'NOT_APPLICABLE',
    received_evidence_id TEXT REFERENCES evidence(id) ON DELETE RESTRICT,
    actor TEXT NOT NULL,
    previous_hash TEXT NOT NULL,
    event_hash TEXT NOT NULL UNIQUE
);
CREATE TRIGGER IF NOT EXISTS records_requests_no_update
BEFORE UPDATE ON public_records_requests BEGIN SELECT RAISE(ABORT, 'records request records are append-only'); END;
CREATE TRIGGER IF NOT EXISTS records_requests_no_delete
BEFORE DELETE ON public_records_requests BEGIN SELECT RAISE(ABORT, 'records request records are append-only'); END;
CREATE TRIGGER IF NOT EXISTS records_events_no_update
BEFORE UPDATE ON public_records_events BEGIN SELECT RAISE(ABORT, 'records request events are append-only'); END;
CREATE TRIGGER IF NOT EXISTS records_events_no_delete
BEFORE DELETE ON public_records_events BEGIN SELECT RAISE(ABORT, 'records request events are append-only'); END;
CREATE TABLE IF NOT EXISTS custody_events (
    id TEXT PRIMARY KEY,
    evidence_id TEXT NOT NULL REFERENCES evidence(id) ON DELETE RESTRICT,
    action TEXT NOT NULL,
    actor TEXT NOT NULL,
    occurred_at TEXT NOT NULL,
    details TEXT NOT NULL,
    previous_hash TEXT NOT NULL,
    event_hash TEXT NOT NULL UNIQUE
);
CREATE TABLE IF NOT EXISTS audit_events (
    sequence INTEGER PRIMARY KEY AUTOINCREMENT,
    event_id TEXT NOT NULL UNIQUE,
    action TEXT NOT NULL,
    actor TEXT NOT NULL,
    occurred_at TEXT NOT NULL,
    subject_id TEXT NOT NULL,
    details TEXT NOT NULL,
    previous_hash TEXT NOT NULL,
    event_hash TEXT NOT NULL UNIQUE
);
CREATE INDEX IF NOT EXISTS idx_incidents_case_time ON incidents(case_id, occurred_at);
CREATE INDEX IF NOT EXISTS idx_evidence_case ON evidence(case_id);
CREATE INDEX IF NOT EXISTS idx_custody_evidence ON custody_events(evidence_id);
CREATE TRIGGER IF NOT EXISTS evidence_no_update
BEFORE UPDATE ON evidence BEGIN SELECT RAISE(ABORT, 'evidence acquisition record is immutable'); END;
CREATE TRIGGER IF NOT EXISTS evidence_no_delete
BEFORE DELETE ON evidence BEGIN SELECT RAISE(ABORT, 'evidence acquisition record is immutable'); END;
CREATE TRIGGER IF NOT EXISTS custody_no_update
BEFORE UPDATE ON custody_events BEGIN SELECT RAISE(ABORT, 'custody events are append-only'); END;
CREATE TRIGGER IF NOT EXISTS custody_no_delete
BEFORE DELETE ON custody_events BEGIN SELECT RAISE(ABORT, 'custody events are append-only'); END;
CREATE TRIGGER IF NOT EXISTS audit_no_update
BEFORE UPDATE ON audit_events BEGIN SELECT RAISE(ABORT, 'audit events are append-only'); END;
CREATE TRIGGER IF NOT EXISTS audit_no_delete
BEFORE DELETE ON audit_events BEGIN SELECT RAISE(ABORT, 'audit events are append-only'); END;
"""


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def canonical_json(value: dict[str, Any]) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def digest_file(path: Path, chunk_size: int = 1024 * 1024) -> tuple[str, int]:
    digest = hashlib.sha256()
    total = 0
    with path.open("rb") as stream:
        while chunk := stream.read(chunk_size):
            digest.update(chunk)
            total += len(chunk)
    return digest.hexdigest(), total


class Store:
    def __init__(self, root: Path):
        self.root = root.expanduser().resolve()
        self.db_path = self.root / "rights.db"
        self.originals = self.root / "evidence" / "originals"

    def initialize(self) -> None:
        root_existed = self.root.exists()
        if root_existed:
            root_mode = stat.S_IMODE(self.root.stat().st_mode)
            if os.name == "posix" and root_mode & 0o077:
                raise RuntimeError(
                    f"workspace permissions are too broad ({oct(root_mode)}); "
                    "restrict the workspace directory to its owner (for example chmod 700)"
                )
        self.originals.mkdir(parents=True, exist_ok=True)
        db = sqlite3.connect(self.db_path)
        try:
            db.execute("PRAGMA foreign_keys = ON")
            db.executescript(SCHEMA)
            version = db.execute("PRAGMA user_version").fetchone()[0]
            columns = {row[1] for row in db.execute("PRAGMA table_info(legal_issues)")}
            if version < 1:
                db.execute("PRAGMA user_version = 1")
            if version < 2:
                if "adjudication_source" not in columns:
                    db.execute("ALTER TABLE legal_issues ADD COLUMN adjudication_source TEXT NOT NULL DEFAULT ''")
                db.execute("PRAGMA user_version = 2")
            if version < 3:
                # SCHEMA above creates the public-records request/event tables idempotently.
                db.execute("PRAGMA user_version = 3")
            db.commit()
        finally:
            db.close()
        try:
            if not root_existed:
                os.chmod(self.root, 0o700)
            os.chmod(self.db_path, 0o600)
            os.chmod(self.root / "evidence", 0o700)
            os.chmod(self.originals, 0o700)
        except OSError:
            pass

    def connect(self) -> sqlite3.Connection:
        if not self.db_path.exists():
            raise RuntimeError(f"database not initialized: run 'rightsctl --root {self.root} init'")
        db = sqlite3.connect(self.db_path)
        db.row_factory = sqlite3.Row
        db.execute("PRAGMA foreign_keys = ON")
        db.execute("PRAGMA busy_timeout = 5000")
        return db

    @contextmanager
    def connection(self) -> Iterator[sqlite3.Connection]:
        db = self.connect()
        try:
            with db:
                yield db
        finally:
            db.close()

    def _append_audit(self, db: sqlite3.Connection, action: str,
                      actor: str, subject_id: str, details: str) -> None:
        previous = db.execute(
            "SELECT event_hash FROM audit_events ORDER BY sequence DESC LIMIT 1"
        ).fetchone()
        previous_hash = previous["event_hash"] if previous else "0" * 64
        event = {
            "action": action, "actor": actor, "occurred_at": utc_now(),
            "subject_id": subject_id, "details": details,
            "previous_hash": previous_hash,
        }
        event_hash = hashlib.sha256(canonical_json(event).encode("utf-8")).hexdigest()
        db.execute(
            """INSERT INTO audit_events
               (event_id,action,actor,occurred_at,subject_id,details,previous_hash,event_hash)
               VALUES (?,?,?,?,?,?,?,?)""",
            (str(uuid.uuid4()), action, actor, event["occurred_at"], subject_id,
             details, previous_hash, event_hash),
        )

    def create_case(self, title: str, jurisdiction: str, actor: str) -> str:
        if not title.strip() or not jurisdiction.strip() or not actor.strip():
            raise ValueError("title, jurisdiction, and actor are required")
        case_id = str(uuid.uuid4())
        with self.connection() as db:
            db.execute(
                "INSERT INTO cases(id,title,jurisdiction,created_at) VALUES(?,?,?,?)",
                (case_id, title.strip(), jurisdiction.strip(), utc_now()),
            )
            self._append_audit(db, "CASE_CREATED", actor, case_id, "case record created")
        return case_id

    def list_cases(self) -> list[sqlite3.Row]:
        with self.connection() as db:
            return list(db.execute("SELECT * FROM cases ORDER BY created_at,id"))

    def add_incident(self, case_id: str, description: str, actor: str,
                     occurred_at: str | None = None, time_precision: str = "UNKNOWN",
                     timezone_name: str | None = None, location: str | None = None,
                     source_classification: str = "REPORTING_PARTY_ACCOUNT") -> str:
        allowed = {"EXACT", "APPROXIMATE", "UNKNOWN"}
        if time_precision not in allowed:
            raise ValueError(f"time_precision must be one of {sorted(allowed)}")
        if time_precision == "UNKNOWN" and occurred_at:
            raise ValueError("UNKNOWN time precision must not include occurred_at")
        if time_precision != "UNKNOWN" and not occurred_at:
            raise ValueError("EXACT or APPROXIMATE precision requires occurred_at")
        if occurred_at:
            try:
                parsed_time = datetime.fromisoformat(occurred_at.replace("Z", "+00:00"))
            except ValueError as exc:
                raise ValueError("occurred_at must be ISO-8601") from exc
            if time_precision == "EXACT" and parsed_time.utcoffset() is None and not timezone_name:
                raise ValueError("EXACT timestamps require a UTC offset or explicit timezone")
        incident_id = str(uuid.uuid4())
        with self.connection() as db:
            case = db.execute("SELECT id FROM cases WHERE id=?", (case_id,)).fetchone()
            if case is None:
                raise ValueError("case does not exist")
            db.execute(
                """INSERT INTO incidents
                   (id,case_id,occurred_at,time_precision,timezone,location,description,
                    source_classification,created_at) VALUES(?,?,?,?,?,?,?,?,?)""",
                (incident_id, case_id, occurred_at, time_precision, timezone_name,
                 location, description.strip(), source_classification, utc_now()),
            )
            self._append_audit(db, "INCIDENT_ADDED", actor, incident_id,
                               f"case_id={case_id}; source={source_classification}")
        return incident_id

    def ingest_evidence(self, case_id: str, source_file: Path, source_description: str,
                        acquisition_method: str, custodian: str, actor: str,
                        incident_id: str | None = None, limitations: str = "") -> tuple[str, str]:
        source_file = source_file.expanduser()
        if not all(x.strip() for x in (source_description, acquisition_method, custodian, actor)):
            raise ValueError("source description, acquisition method, custodian, and actor are required")
        evidence_id = str(uuid.uuid4())
        temp_path = self.originals / f".{evidence_id}.partial"
        digest = hashlib.sha256()
        size = 0
        try:
            source_flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
            source_fd = os.open(source_file, source_flags)
            with os.fdopen(source_fd, "rb") as src, temp_path.open("xb") as dst:
                before = os.fstat(src.fileno())
                if not stat.S_ISREG(before.st_mode):
                    raise ValueError("evidence source must be a regular, non-symlink file")
                while chunk := src.read(1024 * 1024):
                    digest.update(chunk)
                    size += len(chunk)
                    if size > 2 * 1024 * 1024 * 1024:
                        raise ValueError("evidence exceeds the 2 GiB ingestion limit")
                    dst.write(chunk)
                dst.flush()
                os.fsync(dst.fileno())
                after = os.fstat(src.fileno())
            if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
                raise ValueError("source file changed during acquisition; retry with a stable source")
            sha256 = digest.hexdigest()
            destination = self.originals / sha256
            if destination.exists() or destination.is_symlink():
                destination_stat = destination.lstat()
                if stat.S_ISLNK(destination_stat.st_mode) or not stat.S_ISREG(destination_stat.st_mode):
                    raise RuntimeError("content-addressed evidence path is not a regular file")
                existing_hash, existing_size = digest_file(destination)
                if existing_hash != sha256 or existing_size != size:
                    raise RuntimeError("existing content-addressed evidence file failed verification")
                temp_path.unlink()
            else:
                os.chmod(temp_path, 0o400)
                os.replace(temp_path, destination)
                try:
                    os.chmod(destination, 0o400)
                except OSError:
                    pass
            stored_path = str(destination.relative_to(self.root))
            with self.connection() as db:
                if db.execute("SELECT 1 FROM cases WHERE id=?", (case_id,)).fetchone() is None:
                    raise ValueError("case does not exist")
                if incident_id and db.execute(
                    "SELECT 1 FROM incidents WHERE id=? AND case_id=?", (incident_id, case_id)
                ).fetchone() is None:
                    raise ValueError("incident does not exist in the selected case")
                db.execute(
                    """INSERT INTO evidence
                       (id,case_id,incident_id,original_filename,stored_path,file_type,size_bytes,
                        sha256,received_at,source_description,acquisition_method,custodian,
                        limitations,created_at)
                       VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)""",
                    (evidence_id, case_id, incident_id, source_file.name,
                     stored_path, source_file.suffix.lower().lstrip(".") or "unknown",
                     size, sha256, utc_now(), source_description.strip(),
                     acquisition_method.strip(), custodian.strip(), limitations, utc_now()),
                )
                self._append_custody(db, evidence_id, "ACQUIRED", actor,
                                     f"sha256={sha256}; bytes={size}; method={acquisition_method}")
                self._append_audit(db, "EVIDENCE_INGESTED", actor, evidence_id,
                                   f"sha256={sha256}; bytes={size}")
            return evidence_id, sha256
        except Exception:
            if temp_path.exists():
                temp_path.unlink()
            raise

    def _append_custody(self, db: sqlite3.Connection, evidence_id: str,
                        action: str, actor: str, details: str) -> None:
        previous = db.execute(
            "SELECT event_hash FROM custody_events WHERE evidence_id=? ORDER BY rowid DESC LIMIT 1",
            (evidence_id,),
        ).fetchone()
        previous_hash = previous["event_hash"] if previous else "0" * 64
        occurred_at = utc_now()
        event = {"evidence_id": evidence_id, "action": action, "actor": actor,
                 "occurred_at": occurred_at, "details": details, "previous_hash": previous_hash}
        event_hash = hashlib.sha256(canonical_json(event).encode("utf-8")).hexdigest()
        db.execute(
            """INSERT INTO custody_events
               (id,evidence_id,action,actor,occurred_at,details,previous_hash,event_hash)
               VALUES(?,?,?,?,?,?,?,?)""",
            (str(uuid.uuid4()), evidence_id, action, actor, occurred_at,
             details, previous_hash, event_hash),
        )

    def verify_evidence(self, evidence_id: str) -> tuple[bool, str]:
        with self.connection() as db:
            row = db.execute("SELECT * FROM evidence WHERE id=?", (evidence_id,)).fetchone()
        if row is None:
            raise ValueError("evidence item not found")
        path = self.root / row["stored_path"]
        actual_hash, actual_size = digest_file(path)
        ok = actual_hash == row["sha256"] and actual_size == row["size_bytes"]
        return ok, actual_hash

    def record_custody_event(self, evidence_id: str, action: str,
                             actor: str, details: str = "") -> None:
        allowed = {"ACCESSED", "TRANSFERRED", "COPIED", "ANNOTATED_WORKING_COPY_CREATED",
                   "RETURNED", "OTHER"}
        if action not in allowed:
            raise ValueError(f"action must be one of {sorted(allowed)}")
        if not actor.strip():
            raise ValueError("actor is required")
        with self.connection() as db:
            if db.execute("SELECT 1 FROM evidence WHERE id=?", (evidence_id,)).fetchone() is None:
                raise ValueError("evidence item not found")
            self._append_custody(db, evidence_id, action, actor, details)
            self._append_audit(db, "EVIDENCE_" + action, actor, evidence_id, details)

    def create_legal_issue(self, case_id: str, right: str, legal_test: str,
                           classification: str, actor: str,
                           incident_id: str | None = None,
                           supporting_evidence: list[str] | None = None,
                           contradictory_evidence: list[str] | None = None,
                           missing_information: str = "",
                           potential_defenses: str = "",
                           jurisdiction_notes: str = "",
                           attorney_review_required: bool = True,
                           adjudication_source: str = "") -> str:
        allowed = {"POSSIBLE_ISSUE", "EVIDENCE_SUPPORTS", "EVIDENCE_CONTRADICTS",
                   "INSUFFICIENT_INFORMATION", "LEGAL_REVIEW_REQUIRED",
                   "COURT_FOUND_VIOLATION", "COURT_REJECTED_CLAIM"}
        if classification not in allowed:
            raise ValueError(f"classification must be one of {sorted(allowed)}")
        if not right.strip() or not legal_test.strip() or not actor.strip():
            raise ValueError("right, legal test, and actor are required")
        if classification in {"COURT_FOUND_VIOLATION", "COURT_REJECTED_CLAIM"}:
            if not adjudication_source.strip():
                raise ValueError("court classifications require an adjudication source citation or URL")
            if not attorney_review_required:
                raise ValueError("court classifications must remain flagged for attorney review")
        supporting = list(dict.fromkeys(supporting_evidence or []))
        contradictory = list(dict.fromkeys(contradictory_evidence or []))
        issue_id = str(uuid.uuid4())
        with self.connection() as db:
            if db.execute("SELECT 1 FROM cases WHERE id=?", (case_id,)).fetchone() is None:
                raise ValueError("case does not exist")
            if incident_id and db.execute(
                "SELECT 1 FROM incidents WHERE id=? AND case_id=?", (incident_id, case_id)
            ).fetchone() is None:
                raise ValueError("incident does not exist in the selected case")
            all_evidence = set(supporting + contradictory)
            for evidence_id in all_evidence:
                if db.execute(
                    "SELECT 1 FROM evidence WHERE id=? AND case_id=?", (evidence_id, case_id)
                ).fetchone() is None:
                    raise ValueError(f"evidence does not exist in the selected case: {evidence_id}")
            db.execute(
                """INSERT INTO legal_issues
                   (id,case_id,incident_id,right_potentially_implicated,legal_test,
                    classification,adjudication_source,missing_information,potential_defenses,jurisdiction_notes,
                    attorney_review_required,created_at)
                   VALUES(?,?,?,?,?,?,?,?,?,?,?,?)""",
                (issue_id, case_id, incident_id, right.strip(), legal_test.strip(),
                 classification, adjudication_source, missing_information, potential_defenses,
                 jurisdiction_notes, int(attorney_review_required), utc_now()),
            )
            for evidence_id in supporting:
                db.execute("INSERT INTO issue_evidence VALUES(?,?,?)",
                           (issue_id, evidence_id, "SUPPORTS"))
            for evidence_id in contradictory:
                db.execute("INSERT INTO issue_evidence VALUES(?,?,?)",
                           (issue_id, evidence_id, "CONTRADICTS"))
            self._append_audit(db, "LEGAL_ISSUE_RECORDED", actor, issue_id,
                               f"classification={classification}; attorney_review_required={int(attorney_review_required)}")
        return issue_id

    def list_legal_issues(self, case_id: str) -> list[dict[str, Any]]:
        with self.connection() as db:
            if db.execute("SELECT 1 FROM cases WHERE id=?", (case_id,)).fetchone() is None:
                raise ValueError("case does not exist")
            issues = [dict(row) for row in db.execute(
                "SELECT * FROM legal_issues WHERE case_id=? ORDER BY created_at,id", (case_id,)
            )]
            for issue in issues:
                issue["evidence_links"] = [dict(row) for row in db.execute(
                    "SELECT evidence_id,relationship FROM issue_evidence WHERE issue_id=? ORDER BY relationship,evidence_id",
                    (issue["id"],)
                )]
        return issues

    def add_public_records_request(self, case_id: str, agency: str, request_date: str,
                                   subject: str, legal_basis: str, scope: str,
                                   actor: str, response_deadline: str | None = None) -> str:
        for label, value in (("request_date", request_date), ("response_deadline", response_deadline)):
            if value:
                try:
                    from datetime import date
                    date.fromisoformat(value)
                except ValueError as exc:
                    raise ValueError(f"{label} must be YYYY-MM-DD") from exc
        if not all(x.strip() for x in (agency, subject, legal_basis, scope, actor)):
            raise ValueError("agency, subject, legal basis, scope, and actor are required")
        request_id = str(uuid.uuid4())
        with self.connection() as db:
            if db.execute("SELECT 1 FROM cases WHERE id=?", (case_id,)).fetchone() is None:
                raise ValueError("case does not exist")
            db.execute(
                """INSERT INTO public_records_requests
                   (id,case_id,agency,request_date,subject,legal_basis,scope,response_deadline,created_at)
                   VALUES(?,?,?,?,?,?,?,?,?)""",
                (request_id, case_id, agency.strip(), request_date, subject.strip(),
                 legal_basis.strip(), scope.strip(), response_deadline, utc_now()),
            )
            self._append_audit(db, "PUBLIC_RECORDS_REQUEST_CREATED", actor, request_id,
                               f"agency={agency}; request_date={request_date}")
        return request_id

    def append_public_records_event(self, request_id: str, event_type: str, event_date: str,
                                    actor: str, details: str = "", redactions: str = "",
                                    exemptions: str = "", appeal_status: str = "NOT_APPLICABLE",
                                    received_evidence_id: str | None = None) -> str:
        allowed_events = {"ACKNOWLEDGED", "CLARIFICATION_REQUESTED", "FEE_NOTICE",
                          "PARTIAL_RESPONSE", "FINAL_RESPONSE", "DENIAL", "APPEAL_FILED",
                          "APPEAL_DECISION", "DOCUMENTS_RECEIVED", "OTHER"}
        allowed_appeal = {"NOT_APPLICABLE", "NOT_FILED", "PENDING", "GRANTED",
                          "DENIED", "PARTIALLY_GRANTED", "CLOSED"}
        if event_type not in allowed_events or appeal_status not in allowed_appeal:
            raise ValueError("invalid public-records event type or appeal status")
        try:
            from datetime import date
            date.fromisoformat(event_date)
        except ValueError as exc:
            raise ValueError("event_date must be YYYY-MM-DD") from exc
        if not actor.strip():
            raise ValueError("actor is required")
        event_id = str(uuid.uuid4())
        with self.connection() as db:
            request = db.execute(
                "SELECT case_id FROM public_records_requests WHERE id=?", (request_id,)
            ).fetchone()
            if request is None:
                raise ValueError("public-records request not found")
            if received_evidence_id and db.execute(
                "SELECT 1 FROM evidence WHERE id=? AND case_id=?",
                (received_evidence_id, request["case_id"]),
            ).fetchone() is None:
                raise ValueError("received evidence must belong to the request's case")
            previous = db.execute(
                "SELECT event_hash FROM public_records_events WHERE request_id=? ORDER BY rowid DESC LIMIT 1",
                (request_id,),
            ).fetchone()
            previous_hash = previous["event_hash"] if previous else "0" * 64
            payload = {"request_id": request_id, "event_type": event_type,
                       "event_date": event_date, "details": details,
                       "redactions": redactions, "exemptions": exemptions,
                       "appeal_status": appeal_status,
                       "received_evidence_id": received_evidence_id,
                       "actor": actor, "previous_hash": previous_hash}
            event_hash = hashlib.sha256(canonical_json(payload).encode("utf-8")).hexdigest()
            db.execute(
                """INSERT INTO public_records_events
                   (id,request_id,event_type,event_date,details,redactions,exemptions,
                    appeal_status,received_evidence_id,actor,previous_hash,event_hash)
                   VALUES(?,?,?,?,?,?,?,?,?,?,?,?)""",
                (event_id, request_id, event_type, event_date, details, redactions,
                 exemptions, appeal_status, received_evidence_id, actor,
                 previous_hash, event_hash),
            )
            self._append_audit(db, "PUBLIC_RECORDS_EVENT_ADDED", actor, event_id,
                               f"request_id={request_id}; event_type={event_type}")
        return event_id

    def list_public_records_requests(self, case_id: str) -> list[dict[str, Any]]:
        with self.connection() as db:
            if db.execute("SELECT 1 FROM cases WHERE id=?", (case_id,)).fetchone() is None:
                raise ValueError("case does not exist")
            requests = [dict(row) for row in db.execute(
                "SELECT * FROM public_records_requests WHERE case_id=? ORDER BY request_date,id",
                (case_id,),
            )]
            for request in requests:
                request["events"] = [dict(row) for row in db.execute(
                    "SELECT * FROM public_records_events WHERE request_id=? ORDER BY rowid",
                    (request["id"],),
                )]
                request["current_status"] = (
                    request["events"][-1]["event_type"] if request["events"] else request["status"]
                )
        return requests

    def timeline(self, case_id: str) -> list[sqlite3.Row]:
        with self.connection() as db:
            if db.execute("SELECT 1 FROM cases WHERE id=?", (case_id,)).fetchone() is None:
                raise ValueError("case does not exist")
            return list(db.execute(
                """SELECT i.*, GROUP_CONCAT(e.id) AS evidence_ids
                   FROM incidents i LEFT JOIN evidence e ON e.incident_id=i.id
                   WHERE i.case_id=?
                   GROUP BY i.id
                   ORDER BY CASE WHEN i.occurred_at IS NULL THEN 1 ELSE 0 END,
                            i.occurred_at, i.created_at""", (case_id,)
            ))

    def export_case(self, case_id: str) -> dict[str, Any]:
        with self.connection() as db:
            case = db.execute("SELECT * FROM cases WHERE id=?", (case_id,)).fetchone()
            if case is None:
                raise ValueError("case does not exist")
            incidents = [dict(x) for x in db.execute(
                "SELECT * FROM incidents WHERE case_id=? ORDER BY created_at", (case_id,))]
            evidence = [dict(x) for x in db.execute(
                "SELECT * FROM evidence WHERE case_id=? ORDER BY created_at", (case_id,))]
            custody = [dict(x) for x in db.execute(
                """SELECT c.* FROM custody_events c JOIN evidence e ON e.id=c.evidence_id
                   WHERE e.case_id=? ORDER BY c.rowid""", (case_id,))]
            issues = [dict(x) for x in db.execute(
                "SELECT * FROM legal_issues WHERE case_id=? ORDER BY created_at", (case_id,))]
            records_requests = [dict(x) for x in db.execute(
                "SELECT * FROM public_records_requests WHERE case_id=? ORDER BY request_date", (case_id,))]
            for request in records_requests:
                request["events"] = [dict(x) for x in db.execute(
                    "SELECT * FROM public_records_events WHERE request_id=? ORDER BY rowid",
                    (request["id"],))]
            for issue in issues:
                issue["evidence_links"] = [dict(x) for x in db.execute(
                    "SELECT evidence_id,relationship FROM issue_evidence WHERE issue_id=? ORDER BY relationship,evidence_id",
                    (issue["id"],))]
        return {"case": dict(case), "incidents": incidents,
                "evidence": evidence, "custody_events": custody, "legal_issues": issues,
                "public_records_requests": records_requests,
                "disclaimer": "Records are not findings of fact or legal conclusions."}

    def verify_audit_chains(self) -> tuple[bool, list[str]]:
        errors: list[str] = []
        with self.connection() as db:
            for evidence in db.execute("SELECT id FROM evidence ORDER BY id"):
                previous = "0" * 64
                rows = db.execute(
                    "SELECT * FROM custody_events WHERE evidence_id=? ORDER BY rowid",
                    (evidence["id"],)
                )
                custody_rows = list(rows)
                if not custody_rows:
                    errors.append(f"missing custody record for evidence {evidence['id']}")
                for row in custody_rows:
                    payload = {"evidence_id": row["evidence_id"], "action": row["action"],
                               "actor": row["actor"], "occurred_at": row["occurred_at"],
                               "details": row["details"], "previous_hash": row["previous_hash"]}
                    expected = hashlib.sha256(canonical_json(payload).encode("utf-8")).hexdigest()
                    if row["previous_hash"] != previous or row["event_hash"] != expected:
                        errors.append(f"custody chain invalid for evidence {evidence['id']} at event {row['id']}")
                    previous = row["event_hash"]
            for request in db.execute("SELECT id FROM public_records_requests ORDER BY id"):
                previous = "0" * 64
                rows = db.execute(
                    "SELECT * FROM public_records_events WHERE request_id=? ORDER BY rowid",
                    (request["id"],),
                )
                for row in rows:
                    payload = {"request_id": row["request_id"], "event_type": row["event_type"],
                               "event_date": row["event_date"], "details": row["details"],
                               "redactions": row["redactions"], "exemptions": row["exemptions"],
                               "appeal_status": row["appeal_status"],
                               "received_evidence_id": row["received_evidence_id"],
                               "actor": row["actor"], "previous_hash": row["previous_hash"]}
                    expected = hashlib.sha256(canonical_json(payload).encode("utf-8")).hexdigest()
                    if row["previous_hash"] != previous or row["event_hash"] != expected:
                        errors.append(f"public-records chain invalid for request {request['id']} at event {row['id']}")
                    previous = row["event_hash"]
            previous = "0" * 64
            for row in db.execute("SELECT * FROM audit_events ORDER BY sequence"):
                payload = {"action": row["action"], "actor": row["actor"],
                           "occurred_at": row["occurred_at"], "subject_id": row["subject_id"],
                           "details": row["details"], "previous_hash": row["previous_hash"]}
                expected = hashlib.sha256(canonical_json(payload).encode("utf-8")).hexdigest()
                if row["previous_hash"] != previous or row["event_hash"] != expected:
                    errors.append(f"audit chain invalid at sequence {row['sequence']}")
                previous = row["event_hash"]
        return not errors, errors
