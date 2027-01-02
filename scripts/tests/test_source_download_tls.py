#!/usr/bin/env python3
"""Unit tests for the source-download TLS policy checker."""

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_source_download_tls import find_tls_bypasses, scan_user_makefiles


class SourceDownloadTLSTest(unittest.TestCase):
    def test_certificate_verified_https_commands_are_allowed(self) -> None:
        contents = (
            "SRC_URL = https://example.invalid/source.tar.gz\n"
            "wget --timeout=20 -O source.tar.gz $(SRC_URL)\n"
            "curl --fail --location https://example.invalid/file\n"
        )
        self.assertEqual(find_tls_bypasses("pkg/Makefile", contents), [])

    def test_wget_certificate_bypass_is_rejected(self) -> None:
        findings = find_tls_bypasses(
            "pkg/Makefile", "wget --no-check-certificate https://example.invalid/a\n"
        )
        self.assertEqual(len(findings), 1)
        self.assertIn("pkg/Makefile:1", findings[0])
        self.assertIn("wget disables TLS", findings[0])

    def test_curl_insecure_long_and_short_flags_are_rejected(self) -> None:
        findings = find_tls_bypasses(
            "pkg/Makefile",
            "curl --insecure https://example.invalid/a\n"
            "curl -kL https://example.invalid/b\n",
        )
        self.assertEqual(len(findings), 2)

    def test_comments_do_not_create_false_positives(self) -> None:
        contents = (
            "# wget --no-check-certificate https://example.invalid/old\n"
            "# curl -k https://example.invalid/old\n"
        )
        self.assertEqual(find_tls_bypasses("pkg/Makefile", contents), [])

    def test_scanner_checks_every_top_level_package_makefile(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            package = root / "trunk" / "user" / "sample-package"
            package.mkdir(parents=True)
            (package / "Makefile").write_text(
                "wget --no-check-certificate https://example.invalid/source\n",
                encoding="utf-8",
            )
            count, findings = scan_user_makefiles(root)
        self.assertEqual(count, 1)
        self.assertEqual(len(findings), 1)
        self.assertIn("sample-package/Makefile:1", findings[0])


if __name__ == "__main__":
    unittest.main()
