#!/usr/bin/env python3
"""Validate Samba LDAP filter escape memcpy patch and its application."""

import re
import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "506-fix-ldap-escape-stringop-truncation.patch"
)
TEST = Path("trunk/user/samba36/tests/ldap_escape_copy.c")

OLD_LINE = "\t\t\tstrncpy (p, sub, 3);"
NEW_LINE = "\t\t\tmemcpy(p, sub, 3);"


def validate_patch(patch: str) -> None:
    lines = patch.splitlines()
    assert lines[0] == "--- a/source3/lib/ldap_escape.c"
    assert lines[1] == "+++ b/source3/lib/ldap_escape.c"
    hunks = [
        (index, re.match(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", line))
        for index, line in enumerate(lines)
    ]
    hunks = [(index, match) for index, match in hunks if match is not None]
    assert len(hunks) == 1, f"expected one source hunk, found {len(hunks)}"
    index, match = hunks[0]
    assert int(match.group(2) or "1") == 1
    assert int(match.group(4) or "1") == 1
    assert lines[index + 1:] == ["-" + OLD_LINE, "+" + NEW_LINE]
    assert not any("strncpy" in line for line in lines if line.startswith("+"))


def verify_patch_applies(patch: str) -> None:
    # The firmware build applies this patch to the actual Samba 3.6.25 archive.
    # This host fixture pins the exact upstream file path and vulnerable line.
    with tempfile.TemporaryDirectory(prefix="samba-ldap-escape-patch-") as tmp:
        source = Path(tmp) / "source3/lib/ldap_escape.c"
        source.parent.mkdir(parents=True)
        fixture = ["/* unrelated source context */"] * 78 + [OLD_LINE]
        source.write_text("\n".join(fixture) + "\n", encoding="utf-8")

        dry_run = subprocess.run(
            ["patch", "--dry-run", "--batch", "-p1"],
            input=patch,
            text=True,
            cwd=tmp,
            capture_output=True,
            check=False,
        )
        assert dry_run.returncode == 0, dry_run.stdout + dry_run.stderr

        applied = subprocess.run(
            ["patch", "--batch", "-p1"],
            input=patch,
            text=True,
            cwd=tmp,
            capture_output=True,
            check=False,
        )
        assert applied.returncode == 0, applied.stdout + applied.stderr
        result = source.read_text(encoding="utf-8").splitlines()
        assert result[78] == NEW_LINE
        assert not any(line == OLD_LINE for line in result)


def main() -> None:
    patch = PATCH.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")

    assert OLD_LINE in patch
    assert NEW_LINE in patch
    assert "memcpy(p, sub, 3)" in test
    assert "static const char expected[]" in test
    assert "strcmp(output, expected)" in test

    validate_patch(patch)
    verify_patch_applies(patch)
    print("Samba LDAP escape memcpy patch application contract: PASS")


if __name__ == "__main__":
    main()
