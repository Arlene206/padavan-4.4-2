#!/usr/bin/env python3
"""Reject source-download commands that disable TLS certificate verification."""

from __future__ import annotations

import re
import sys
from pathlib import Path


def find_tls_bypasses(relative_path: str, contents: str) -> list[str]:
    findings: list[str] = []
    for line_number, raw_line in enumerate(contents.splitlines(), start=1):
        command = raw_line.lstrip()
        if not command or command.startswith("#"):
            continue
        command = raw_line.split("#", 1)[0]
        if "--no-check-certificate" in command:
            findings.append(
                f"{relative_path}:{line_number}: wget disables TLS certificate verification"
            )
        if "--insecure" in command:
            findings.append(
                f"{relative_path}:{line_number}: download command disables TLS certificate verification"
            )
        if re.search(r"\bcurl\b", command) and re.search(
            r"(?<!\S)-k[A-Za-z]*(?=\s|$)", command
        ):
            findings.append(
                f"{relative_path}:{line_number}: curl -k disables TLS certificate verification"
            )
    return findings


def scan_user_makefiles(repository_root: Path) -> tuple[int, list[str]]:
    package_root = repository_root / "trunk" / "user"
    if not package_root.is_dir():
        raise FileNotFoundError(f"package directory does not exist: {package_root}")

    makefiles = sorted(package_root.glob("*/Makefile"))
    findings: list[str] = []
    for makefile in makefiles:
        relative_path = makefile.relative_to(repository_root).as_posix()
        try:
            contents = makefile.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as exc:
            findings.append(f"{relative_path}: unable to read Makefile: {exc}")
            continue
        findings.extend(find_tls_bypasses(relative_path, contents))
    return len(makefiles), findings


def main() -> int:
    repository_root = Path(__file__).resolve().parents[1]
    try:
        scanned, findings = scan_user_makefiles(repository_root)
    except OSError as exc:
        print(f"source-download TLS policy: ERROR: {exc}", file=sys.stderr)
        return 2

    if findings:
        print("\n".join(findings), file=sys.stderr)
        return 1

    print(
        f"source-download TLS policy: PASS "
        f"({scanned} top-level package Makefiles scanned)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
