#!/usr/bin/env python3
"""Verify Samba CLI diagnostics never pass a NULL share pointer to %s."""

import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "508-fix-null-share-name-diagnostic.patch"
)
BS = chr(92)
CASES = {
    "source3/utils/smbcacls.c": {
        "line": 1307,
        "context": [
            "\\tshare = strchr_m(server,'\\\\');",
            "\\tif (!share) {",
            '\\t\\tprintf("Invalid argument: %s\\\\n", share);',
            "\\t\\treturn -1;",
            "\\t}",
        ],
        "replacement": '\\t\\tprintf("Invalid argument: missing share name\\\\n");',
    },
    "source3/utils/smbcquotas.c": {
        "line": 701,
        "context": [
            "\\tshare = strchr_m(server,'\\\\');",
            "\\tif (!share) {",
            '\\t\\tprintf("Invalid argument: %s\\\\n", share);',
            "\\t\\texit(EXIT_PARSE_ERROR);",
            "\\t}",
        ],
        "replacement": '\\t\\tprintf("Invalid argument: missing share name\\\\n");',
    },
}


def verify_patch_applies(patch_text: str) -> None:
    with tempfile.TemporaryDirectory(prefix="samba-null-share-diagnostic-") as tmp:
        root = Path(tmp)
        for relative_path, case in CASES.items():
            source = root / relative_path
            source.parent.mkdir(parents=True, exist_ok=True)
            filler = ["/* unrelated source context */"] * (case["line"] - 1)
            source.write_text(
                "\\n".join(filler + case["context"]) + "\\n",
                encoding="utf-8",
            )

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

        for relative_path, case in CASES.items():
            lines = (root / relative_path).read_text(encoding="utf-8").splitlines()
            changed = lines[case["line"] + 1]
            assert changed == case["replacement"], (
                relative_path + ": null share diagnostic was not replaced"
            )
            assert not any(
                "Invalid argument: %s" in line and "share);" in line
                for line in lines
            )


def main() -> None:
    patch_text = PATCH.read_text(encoding="utf-8")
    assert patch_text.count("--- a/source3/utils/") == 2
    assert patch_text.count(
        'printf("Invalid argument: missing share name' + BS + 'n");'
    ) == 2
    verify_patch_applies(patch_text)
    print("Samba null share-name diagnostic patch application: PASS")


if __name__ == "__main__":
    main()
