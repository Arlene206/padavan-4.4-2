#!/usr/bin/env python3
"""Verify the Samba smbd rename hash is initialized before unconditional use."""

import re
import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "507-fix-uninitialized-smbd-rename-name-hash.patch"
)
OLD_DECL = "\tuint32_t new_name_hash;"
NEW_DECL = "\tuint32_t new_name_hash = 0;"
CONTEXT = [
    "\tfiles_struct *fsp;",
    "\tbool did_rename = False;",
    "\tNTSTATUS status;",
    OLD_DECL,
]


def validate_patch(patch_text: str) -> None:
    lines = patch_text.splitlines()
    assert lines[:2] == [
        "--- a/source3/smbd/reply.c",
        "+++ b/source3/smbd/reply.c",
    ]
    hunks = [
        (i, re.match(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", line))
        for i, line in enumerate(lines)
    ]
    hunks = [(i,m) for i,m in hunks if m]
    assert len(hunks) == 1, f"expected one hunk, found {len(hunks)}"
    index, match = hunks[0]
    assert int(match.group(1)) == 5828
    assert int(match.group(2) or "1") == 4
    assert int(match.group(3)) == 5828
    assert int(match.group(4) or "1") == 4
    assert lines[index + 1:] == [
        " " + CONTEXT[0],
        " " + CONTEXT[1],
        " " + CONTEXT[2],
        "-" + OLD_DECL,
        "+" + NEW_DECL,
    ]


def verify_patch_applies(patch_text: str) -> None:
    # Keep the relevant production declaration at its upstream line number so
    # a stale hunk location or a changed surrounding declaration is detected.
    with tempfile.TemporaryDirectory(prefix="samba-rename-name-hash-") as tmp:
        root = Path(tmp)
        source = root / "source3/smbd/reply.c"
        source.parent.mkdir(parents=True)
        fixture = ["/* unrelated source context */"] * 5827 + CONTEXT
        source.write_text("\n".join(fixture) + "\n", encoding="utf-8")

        dry_run = subprocess.run(
            ["patch", "--dry-run", "--batch", "-p1"],
            input=patch_text,
            text=True,
            cwd=root,
            capture_output=True,
            check=False,
        )
        assert dry_run.returncode == 0, dry_run.stdout + dry_run.stderr

        applied = subprocess.run(
            ["patch", "--batch", "-p1"],
            input=patch_text,
            text=True,
            cwd=root,
            capture_output=True,
            check=False,
        )
        assert applied.returncode == 0, applied.stdout + applied.stderr
        result = source.read_text(encoding="utf-8").splitlines()
        assert result[5830] == NEW_DECL
        assert OLD_DECL not in result


def main() -> None:
    patch_text = PATCH.read_text(encoding="utf-8")
    validate_patch(patch_text)
    verify_patch_applies(patch_text)
    print("Samba smbd rename name-hash initialization patch application: PASS")


if __name__ == "__main__":
    main()
