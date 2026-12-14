from __future__ import annotations

import io
import unittest
from contextlib import redirect_stdout

from rightsctl.cli import main


class CliTests(unittest.TestCase):
    def test_search_legal_register(self) -> None:
        output = io.StringIO()
        with redirect_stdout(output):
            result = main(["law", "search", "--query", "Monell"])
        self.assertEqual(result, 0)
        self.assertIn("Monell v. Department of Social Services", output.getvalue())
        self.assertIn("UNVERIFIED", output.getvalue())

    def test_list_legal_registers(self) -> None:
        output = io.StringIO()
        with redirect_stdout(output):
            result = main(["law", "list"])
        self.assertEqual(result, 0)
        self.assertIn("18 U.S.C. § 242", output.getvalue())
        self.assertIn("42 U.S.C. § 1983", output.getvalue())


if __name__ == "__main__":
    unittest.main()
