from __future__ import annotations

import argparse
import json
import os
import sys
import sys
from pathlib import Path

from .store import Store


def _actor(value: str | None) -> str:
    return value or os.environ.get("RIGHTSCTL_ACTOR") or "local-user"


def _legal_register(filename: str) -> dict:
    source_path = Path(__file__).resolve().parents[1] / "legal" / filename
    installed_path = Path(sys.prefix) / "share" / "civil-rights" / "legal" / filename
    path = source_path if source_path.exists() else installed_path
    if not path.exists():
        raise RuntimeError(f"legal register is not installed: {filename}")
    return json.loads(path.read_text(encoding="utf-8"))


def _flatten_text(value) -> str:
    if isinstance(value, dict):
        return " ".join(_flatten_text(item) for item in value.values())
    if isinstance(value, list):
        return " ".join(_flatten_text(item) for item in value)
    return str(value) if value is not None else ""


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="rightsctl",
        description="Local-first civil-rights case and evidence documentation CLI.",
        epilog="This tool records information; it does not determine whether a law was violated.",
    )
    parser.add_argument("--root", type=Path, default=Path(".rightsctl"),
                        help="private workspace directory (default: .rightsctl)")
    parser.add_argument("--actor", help="name/identifier for the local custody/audit record")
    sub = parser.add_subparsers(dest="command", required=True)

    sub.add_parser("init", help="initialize the local case database and evidence store")

    case = sub.add_parser("case", help="case management")
    case_sub = case.add_subparsers(dest="case_command", required=True)
    create = case_sub.add_parser("create")
    create.add_argument("--title", required=True)
    create.add_argument("--jurisdiction", required=True)
    case_sub.add_parser("list")

    incident = sub.add_parser("incident", help="incident documentation")
    incident_sub = incident.add_subparsers(dest="incident_command", required=True)
    add = incident_sub.add_parser("add")
    add.add_argument("--case-id", required=True)
    add.add_argument("--description", required=True)
    add.add_argument("--occurred-at")
    add.add_argument("--time-precision", choices=["EXACT", "APPROXIMATE", "UNKNOWN"],
                     default="UNKNOWN")
    add.add_argument("--timezone")
    add.add_argument("--location")
    add.add_argument("--source-classification",
                     choices=["DIRECT_OBSERVATION", "WITNESS_STATEMENT", "DOCUMENTARY_RECORD",
                              "HEARSAY", "INFERENCE", "ANALYST_INTERPRETATION",
                              "JUDICIAL_FINDING", "REPORTING_PARTY_ACCOUNT", "UNKNOWN"],
                     default="REPORTING_PARTY_ACCOUNT")

    evidence = sub.add_parser("evidence", help="preserve and verify evidence files")
    evidence_sub = evidence.add_subparsers(dest="evidence_command", required=True)
    ingest = evidence_sub.add_parser("ingest")
    ingest.add_argument("--case-id", required=True)
    ingest.add_argument("--incident-id")
    ingest.add_argument("--file", type=Path, required=True)
    ingest.add_argument("--source", required=True, help="source description")
    ingest.add_argument("--method", required=True, help="how the file was acquired")
    ingest.add_argument("--custodian", required=True)
    ingest.add_argument("--limitations", default="")
    verify = evidence_sub.add_parser("verify")
    verify.add_argument("--evidence-id", required=True)
    custody = evidence_sub.add_parser("custody", help="append a custody/access event")
    custody_sub = custody.add_subparsers(dest="custody_command", required=True)
    custody_add = custody_sub.add_parser("add")
    custody_add.add_argument("--evidence-id", required=True)
    custody_add.add_argument("--action", choices=["ACCESSED", "TRANSFERRED", "COPIED",
                              "ANNOTATED_WORKING_COPY_CREATED", "RETURNED", "OTHER"],
                             required=True)
    custody_add.add_argument("--details", default="")

    issue = sub.add_parser("issue", help="record a structured, non-adjudicative rights issue")
    issue_sub = issue.add_subparsers(dest="issue_command", required=True)
    issue_add = issue_sub.add_parser("add")
    issue_add.add_argument("--case-id", required=True)
    issue_add.add_argument("--incident-id")
    issue_add.add_argument("--right", required=True)
    issue_add.add_argument("--legal-test", required=True)
    issue_add.add_argument("--classification",
        choices=["POSSIBLE_ISSUE", "EVIDENCE_SUPPORTS", "EVIDENCE_CONTRADICTS",
                 "INSUFFICIENT_INFORMATION", "LEGAL_REVIEW_REQUIRED",
                 "COURT_FOUND_VIOLATION", "COURT_REJECTED_CLAIM"],
        default="INSUFFICIENT_INFORMATION")
    issue_add.add_argument("--supporting-evidence-id", action="append", default=[])
    issue_add.add_argument("--contradictory-evidence-id", action="append", default=[])
    issue_add.add_argument("--missing-information", default="")
    issue_add.add_argument("--potential-defenses", default="")
    issue_add.add_argument("--jurisdiction-notes", default="")
    issue_add.add_argument("--adjudication-source", default="",
                            help="required citation/URL when recording a court finding")
    issue_add.add_argument("--attorney-review-not-required", action="store_false",
                           dest="attorney_review_required", default=True)
    issue_sub.add_parser("list").add_argument("--case-id", required=True)

    law = sub.add_parser("law", help="search the initial federal statute and case citation registers")
    law_sub = law.add_subparsers(dest="law_command", required=True)
    law_sub.add_parser("list")
    law_search = law_sub.add_parser("search")
    law_search.add_argument("--query", required=True)

    records = sub.add_parser("records", help="track FOIA and state public-records requests")
    records_sub = records.add_subparsers(dest="records_command", required=True)
    request = records_sub.add_parser("request")
    request_sub = request.add_subparsers(dest="request_command", required=True)
    request_add = request_sub.add_parser("add")
    request_add.add_argument("--case-id", required=True)
    request_add.add_argument("--agency", required=True)
    request_add.add_argument("--request-date", required=True)
    request_add.add_argument("--subject", required=True)
    request_add.add_argument("--legal-basis", required=True)
    request_add.add_argument("--scope", required=True)
    request_add.add_argument("--response-deadline")
    request_sub.add_parser("list").add_argument("--case-id", required=True)
    record_event = records_sub.add_parser("event")
    record_event_sub = record_event.add_subparsers(dest="record_event_command", required=True)
    event_add = record_event_sub.add_parser("add")
    event_add.add_argument("--request-id", required=True)
    event_add.add_argument("--event-type", choices=["ACKNOWLEDGED", "CLARIFICATION_REQUESTED",
        "FEE_NOTICE", "PARTIAL_RESPONSE", "FINAL_RESPONSE", "DENIAL", "APPEAL_FILED",
        "APPEAL_DECISION", "DOCUMENTS_RECEIVED", "OTHER"], required=True)
    event_add.add_argument("--event-date", required=True)
    event_add.add_argument("--details", default="")
    event_add.add_argument("--redactions", default="")
    event_add.add_argument("--exemptions", default="")
    event_add.add_argument("--appeal-status", choices=["NOT_APPLICABLE", "NOT_FILED",
        "PENDING", "GRANTED", "DENIED", "PARTIALLY_GRANTED", "CLOSED"],
        default="NOT_APPLICABLE")
    event_add.add_argument("--received-evidence-id")

    timeline = sub.add_parser("timeline", help="view the incident event ledger")
    timeline_sub = timeline.add_subparsers(dest="timeline_command", required=True)
    show = timeline_sub.add_parser("show")
    show.add_argument("--case-id", required=True)

    report = sub.add_parser("report", help="export source-linked case records")
    report_sub = report.add_subparsers(dest="report_command", required=True)
    export = report_sub.add_parser("export-json")
    export.add_argument("--case-id", required=True)
    export.add_argument("--output", type=Path, required=True)

    audit = sub.add_parser("audit", help="verify append-only hash-linked event records")
    audit_sub = audit.add_subparsers(dest="audit_command", required=True)
    audit_sub.add_parser("verify")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    store = Store(args.root)
    actor = _actor(args.actor)
    try:
        if args.command == "init":
            store.initialize()
            print(f"Initialized local workspace: {store.root}")
            print("Storage is not encrypted. Restrict access to this directory and its backups.")
            return 0
        if args.command == "case" and args.case_command == "create":
            case_id = store.create_case(args.title, args.jurisdiction, actor)
            print(case_id)
            return 0
        if args.command == "case" and args.case_command == "list":
            for row in store.list_cases():
                print(f"{row['id']}\t{row['status']}\t{row['jurisdiction']}\t{row['title']}")
            return 0
        if args.command == "incident":
            incident_id = store.add_incident(
                args.case_id, args.description, actor, args.occurred_at,
                args.time_precision, args.timezone, args.location,
                args.source_classification,
            )
            print(incident_id)
            return 0
        if args.command == "evidence" and args.evidence_command == "ingest":
            evidence_id, sha256 = store.ingest_evidence(
                args.case_id, args.file, args.source, args.method, args.custodian,
                actor, args.incident_id, args.limitations,
            )
            print(f"evidence_id={evidence_id}")
            print(f"sha256={sha256}")
            print("NOTE: the digest identifies the bytes acquired; it does not prove authenticity before acquisition.")
            return 0
        if args.command == "evidence" and args.evidence_command == "verify":
            ok, digest = store.verify_evidence(args.evidence_id, actor)
            print(f"sha256={digest}")
            print("VERIFIED: stored bytes match acquisition digest" if ok else "FAILED: stored bytes differ from acquisition digest")
            return 0 if ok else 2
        if args.command == "evidence" and args.evidence_command == "custody":
            store.record_custody_event(args.evidence_id, args.action, actor, args.details)
            print("Custody event appended.")
            return 0
        if args.command == "issue" and args.issue_command == "add":
            issue_id = store.create_legal_issue(
                args.case_id, args.right, args.legal_test, args.classification, actor,
                args.incident_id, args.supporting_evidence_id,
                args.contradictory_evidence_id, args.missing_information,
                args.potential_defenses, args.jurisdiction_notes,
                args.attorney_review_required, args.adjudication_source,
            )
            print(issue_id)
            print("NOTE: issue classification is a research record, not a legal finding.")
            return 0
        if args.command == "issue" and args.issue_command == "list":
            for item in store.list_legal_issues(args.case_id):
                print(f"{item['id']} [{item['classification']}] {item['right_potentially_implicated']}")
                print(f"  legal_test={item['legal_test']}")
                print(f"  attorney_review_required={bool(item['attorney_review_required'])}")
                if item["adjudication_source"]:
                    print(f"  adjudication_source={item['adjudication_source']}")
                print(f"  evidence_links={item['evidence_links']}")
            return 0
        if args.command == "law":
            statutes = _legal_register("statute-register.json").get("authorities", [])
            cases = _legal_register("case-law-register.json").get("cases", [])
            if args.law_command == "list":
                print("STATUTES")
                for item in statutes:
                    print(f"{item['citation']} — {item['title']} [{item['status']}]")
                print("CASES")
                for item in cases:
                    print(f"{item['case_name']}, {item['citation']} [{item['current_precedential_status']}]")
                return 0
            query = args.query.casefold()
            matches = [("STATUTE", item) for item in statutes if query in _flatten_text(item).casefold()]
            matches += [("CASE", item) for item in cases if query in _flatten_text(item).casefold()]
            if not matches:
                print("No matching registered authority.")
                return 0
            for kind, item in matches:
                title = item.get("title") or item.get("case_name")
                citation = item.get("citation")
                status = item.get("status") or item.get("current_precedential_status")
                print(f"{kind}: {citation} — {title} [{status}]")
                print(f"  {item.get('url') or item.get('official_reporter_source') or ''}")
            return 0
        if args.command == "records" and args.records_command == "request":
            if args.request_command == "add":
                request_id = store.add_public_records_request(
                    args.case_id, args.agency, args.request_date, args.subject,
                    args.legal_basis, args.scope, actor, args.response_deadline,
                )
                print(request_id)
                return 0
            if args.request_command == "list":
                for item in store.list_public_records_requests(args.case_id):
                    print(f"{item['id']} [{item['current_status']}] {item['agency']}: {item['subject']}")
                    print(f"  requested={item['request_date']} deadline={item['response_deadline'] or 'not recorded'}")
                    for event in item["events"]:
                        print(f"  {event['event_date']} {event['event_type']} appeal={event['appeal_status']}")
                return 0
        if args.command == "records" and args.records_command == "event":
            if args.record_event_command == "add":
                event_id = store.append_public_records_event(
                    args.request_id, args.event_type, args.event_date, actor,
                    args.details, args.redactions, args.exemptions,
                    args.appeal_status, args.received_evidence_id,
                )
                print(event_id)
                return 0
        if args.command == "timeline":
            for row in store.timeline(args.case_id):
                stamp = row["occurred_at"] or "TIME UNKNOWN"
                print(f"{stamp} [{row['time_precision']}] {row['description']}")
                print(f"  source={row['source_classification']} location={row['location'] or 'unknown'}")
                print(f"  evidence={row['evidence_ids'] or 'none linked'}")
            return 0
        if args.command == "report":
            payload = store.export_case(args.case_id)
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n",
                                   encoding="utf-8")
            print(args.output)
            return 0
        if args.command == "audit":
            ok, errors = store.verify_audit_chains()
            if ok:
                print("Audit and custody hash chains verified.")
                return 0
            for error in errors:
                print(error, file=sys.stderr)
            return 2
    except (ValueError, RuntimeError, OSError) as exc:
        print(f"rightsctl: error: {exc}", file=sys.stderr)
        return 2
    return 1
