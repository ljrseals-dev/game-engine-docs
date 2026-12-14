from __future__ import annotations

import os
import tempfile
import unittest
from pathlib import Path

from rightsctl.store import Store


class StoreTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name) / "workspace"
        self.store = Store(self.root)
        self.store.initialize()
        self.case_id = self.store.create_case("Fictional demonstration", "Federal / fictional", "tester")

    def tearDown(self) -> None:
        self.temp.cleanup()

    @unittest.skipUnless(os.name == "posix", "POSIX permission semantics required")
    def test_reject_insecure_existing_workspace_permissions(self) -> None:
        insecure_root = self.root.parent / "insecure-workspace"
        insecure_root.mkdir()
        insecure_root.chmod(0o755)
        with self.assertRaises(RuntimeError):
            Store(insecure_root).initialize()

    def test_schema_version_is_current(self) -> None:
        with self.store.connection() as db:
            version = db.execute("PRAGMA user_version").fetchone()[0]
        self.assertEqual(version, 3)

    def test_create_case_and_incident(self) -> None:
        incident = self.store.add_incident(
            self.case_id, "Fictional reported event", "tester",
            occurred_at="2026-01-02T03:04:05-06:00", time_precision="EXACT",
            timezone_name="America/Chicago",
        )
        self.assertEqual(len(self.store.timeline(self.case_id)), 1)
        self.assertEqual(self.store.timeline(self.case_id)[0]["id"], incident)

    def test_exact_time_requires_timezone_context(self) -> None:
        with self.assertRaises(ValueError):
            self.store.add_incident(
                self.case_id, "ambiguous exact time", "tester",
                occurred_at="2026-01-01T12:00:00", time_precision="EXACT",
            )
        incident = self.store.add_incident(
            self.case_id, "exact local time", "tester",
            occurred_at="2026-01-01T12:00:00", time_precision="EXACT",
            timezone_name="America/Chicago",
        )
        self.assertEqual(self.store.timeline(self.case_id)[0]["id"], incident)

    def test_unknown_time_does_not_invent_timestamp(self) -> None:
        self.store.add_incident(self.case_id, "Date not known", "tester")
        row = self.store.timeline(self.case_id)[0]
        self.assertIsNone(row["occurred_at"])
        self.assertEqual(row["time_precision"], "UNKNOWN")

    def test_reject_inconsistent_time_precision(self) -> None:
        with self.assertRaises(ValueError):
            self.store.add_incident(
                self.case_id, "bad time", "tester",
                occurred_at="2026-01-01T00:00:00Z", time_precision="UNKNOWN",
            )

    def test_evidence_ingest_hash_and_chain(self) -> None:
        source = self.root.parent / "source.bin"
        source.write_bytes(b"original evidence bytes\x00\x01")
        evidence_id, digest = self.store.ingest_evidence(
            self.case_id, source, "Fictional test fixture", "user supplied copy",
            "tester", "tester", limitations="Synthetic fixture; not real evidence.",
        )
        ok, actual = self.store.verify_evidence(evidence_id)
        self.assertTrue(ok)
        self.assertEqual(actual, digest)
        self.assertTrue(self.store.verify_audit_chains()[0])

    def test_detect_modified_stored_evidence(self) -> None:
        source = self.root.parent / "source.bin"
        source.write_bytes(b"original")
        evidence_id, _ = self.store.ingest_evidence(
            self.case_id, source, "test", "copy", "tester", "tester"
        )
        with self.store.connect() as db:
            stored = db.execute("SELECT stored_path FROM evidence WHERE id=?",
                                (evidence_id,)).fetchone()["stored_path"]
        target = self.root / stored
        target.chmod(0o600)
        target.write_bytes(b"changed")
        ok, _ = self.store.verify_evidence(evidence_id)
        self.assertFalse(ok)

    def test_custody_access_event_is_audited(self) -> None:
        source = self.root.parent / "source.bin"
        source.write_bytes(b"original")
        evidence_id, _ = self.store.ingest_evidence(
            self.case_id, source, "test", "copy", "tester", "tester"
        )
        self.store.record_custody_event(evidence_id, "ACCESSED", "reviewer", "reviewed locally")
        self.assertTrue(self.store.verify_audit_chains()[0])
        with self.store.connection() as db:
            actions = [row["action"] for row in db.execute(
                "SELECT action FROM custody_events WHERE evidence_id=? ORDER BY rowid",
                (evidence_id,),
            )]
        self.assertEqual(actions, ["ACQUIRED", "ACCESSED"])

    def test_reject_symlink_source(self) -> None:
        source = self.root.parent / "actual.bin"
        link = self.root.parent / "linked.bin"
        source.write_bytes(b"original")
        try:
            link.symlink_to(source)
        except (OSError, NotImplementedError):
            self.skipTest("symlinks unavailable on this platform")
        with self.assertRaises(OSError):
            self.store.ingest_evidence(
                self.case_id, link, "test", "copy", "tester", "tester"
            )

    def test_verification_rejects_database_path_escape(self) -> None:
        source = self.root.parent / "source.bin"
        source.write_bytes(b"original")
        evidence_id, _ = self.store.ingest_evidence(
            self.case_id, source, "test", "copy", "tester", "tester"
        )
        with self.store.connection() as db:
            db.execute("DROP TRIGGER evidence_no_update")
            db.execute(
                "UPDATE evidence SET stored_path='../../source.bin' WHERE id=?",
                (evidence_id,),
            )
        with self.assertRaises(RuntimeError):
            self.store.verify_evidence(evidence_id)

    def test_hash_chain_detects_custody_record_tampering(self) -> None:
        source = self.root.parent / "source.bin"
        source.write_bytes(b"original")
        evidence_id, _ = self.store.ingest_evidence(
            self.case_id, source, "test", "copy", "tester", "tester"
        )
        with self.store.connection() as db:
            db.execute("DROP TRIGGER custody_no_update")
            db.execute(
                "UPDATE custody_events SET details='tampered' WHERE evidence_id=?",
                (evidence_id,),
            )
        ok, errors = self.store.verify_audit_chains()
        self.assertFalse(ok)
        self.assertTrue(any("custody chain invalid" in error for error in errors))

    def test_evidence_record_and_custody_are_append_only(self) -> None:
        source = self.root.parent / "source.bin"
        source.write_bytes(b"original")
        evidence_id, _ = self.store.ingest_evidence(
            self.case_id, source, "test", "copy", "tester", "tester"
        )
        with self.store.connect() as db:
            with self.assertRaises(Exception):
                db.execute("UPDATE evidence SET custodian='changed' WHERE id=?", (evidence_id,))
            with self.assertRaises(Exception):
                db.execute("DELETE FROM custody_events WHERE evidence_id=?", (evidence_id,))

    def test_rights_issue_links_supporting_and_contradictory_evidence(self) -> None:
        source_a = self.root.parent / "supporting.bin"
        source_b = self.root.parent / "contradictory.bin"
        source_a.write_bytes(b"support")
        source_b.write_bytes(b"counter")
        supporting_id, _ = self.store.ingest_evidence(
            self.case_id, source_a, "Fictional source A", "copy", "tester", "tester"
        )
        contradictory_id, _ = self.store.ingest_evidence(
            self.case_id, source_b, "Fictional source B", "copy", "tester", "tester"
        )
        issue_id = self.store.create_legal_issue(
            self.case_id, "Fourth Amendment (research prompt)",
            "Identify whether a seizure occurred and apply the controlling test.",
            "INSUFFICIENT_INFORMATION", "tester",
            supporting_evidence=[supporting_id],
            contradictory_evidence=[contradictory_id],
            missing_information="Independent witness account and complete video.",
            potential_defenses="Not yet assessed.",
        )
        issue = self.store.list_legal_issues(self.case_id)[0]
        self.assertEqual(issue["id"], issue_id)
        self.assertEqual(
            {x["evidence_id"]: x["relationship"] for x in issue["evidence_links"]},
            {supporting_id: "SUPPORTS", contradictory_id: "CONTRADICTS"},
        )
        self.assertEqual(issue["classification"], "INSUFFICIENT_INFORMATION")
        self.assertEqual(issue["attorney_review_required"], 1)
        self.assertTrue(self.store.verify_audit_chains()[0])

    def test_court_classification_requires_source_and_review(self) -> None:
        with self.assertRaises(ValueError):
            self.store.create_legal_issue(
                self.case_id, "Fourth Amendment", "Controlling test",
                "COURT_FOUND_VIOLATION", "tester",
            )
        with self.assertRaises(ValueError):
            self.store.create_legal_issue(
                self.case_id, "Fourth Amendment", "Controlling test",
                "COURT_FOUND_VIOLATION", "tester",
                adjudication_source="Fictional Court, No. 00-000 (fictional)",
                attorney_review_required=False,
            )
        issue_id = self.store.create_legal_issue(
            self.case_id, "Fourth Amendment", "Controlling test",
            "COURT_FOUND_VIOLATION", "tester",
            adjudication_source="Fictional Court, No. 00-000 (fictional)",
        )
        self.assertEqual(self.store.list_legal_issues(self.case_id)[0]["id"], issue_id)

    def test_public_records_request_tracks_response_and_received_evidence(self) -> None:
        request_id = self.store.add_public_records_request(
            self.case_id, "Fictional City Records Office", "2026-01-10",
            "Training request", "State public-records act (fictional example)",
            "Request a fictional policy document", "tester", "2026-02-10",
        )
        self.store.append_public_records_event(
            request_id, "ACKNOWLEDGED", "2026-01-12", "tester",
            details="Fictional acknowledgement",
        )
        source = self.root.parent / "response.pdf"
        source.write_bytes(b"fictional response document")
        evidence_id, _ = self.store.ingest_evidence(
            self.case_id, source, "Fictional agency response", "downloaded from public portal",
            "tester", "tester",
        )
        self.store.append_public_records_event(
            request_id, "DOCUMENTS_RECEIVED", "2026-01-20", "tester",
            details="One fictional document received", redactions="Names removed in sample",
            exemptions="Fictional exemption code for training only",
            appeal_status="NOT_FILED", received_evidence_id=evidence_id,
        )
        item = self.store.list_public_records_requests(self.case_id)[0]
        self.assertEqual(item["current_status"], "DOCUMENTS_RECEIVED")
        self.assertEqual(len(item["events"]), 2)
        self.assertEqual(item["events"][-1]["received_evidence_id"], evidence_id)
        self.assertTrue(self.store.verify_audit_chains()[0])

    def test_reject_incident_from_another_case(self) -> None:
        other_case = self.store.create_case("Other fictional case", "Unknown", "tester")
        other_incident = self.store.add_incident(other_case, "Other event", "tester")
        source = self.root.parent / "source.bin"
        source.write_bytes(b"evidence")
        with self.assertRaises(ValueError):
            self.store.ingest_evidence(
                self.case_id, source, "test", "copy", "tester", "tester",
                incident_id=other_incident,
            )


if __name__ == "__main__":
    unittest.main()
