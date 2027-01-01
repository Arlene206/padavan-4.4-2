#!/usr/bin/env python3
"""Verify Samba CLI diagnostics never pass a NULL share pointer to %s."""

import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "508-fix-null-share-name-diagnostic.patch"
)
TAB = chr(9)
BS = chr(92)


def make_case(relative_path: str, line: int, failure_action: str):
    old_diag = TAB * 2 + 'printf("Invalid argument: %s' + BS + 'n", share);'
    replacement = (
        TAB * 2 + 'printf("Invalid argument: missing share name' + BS + 'n");'
    )
    context = [
        TAB + "share = strchr_m(server,'" + BS * 2 + "');",
        TAB + "if (!share) {",
        old_diag,
        TAB * 2 + failure_action,
        TAB + "}",
    ]
    return {"line": line, "context": context, "replacement": replacement}


CASES = {
    "source3/utils/smbcacls.c": make_case("smbcacls.c", 1307, "return -1;"),
    "source3/utils/smbcquotas.c": make_case(
        "smbcquotas.c", 701, "exit(EXIT_PARSE_ERROR);"
    ),
}


def verify_patch_applies(patch_text: str) -> None:
    with tempfile.TemporaryDirectory(prefix="samba-null-share-diagnostic-") as tmp:
        root = Path(tmp)
        for relative_path, case in CASES.items():
            source = root / relative_path
            source.parent.mkdir(parents=True, exist_ok=True)
            filler = ["/* unrelated source context */"] * (case["line"] - 1)
            source.write_text(
                "\n".join(filler + case["context"]) + "\n",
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
    expected = 'printf("Invalid argument: missing share name' + BS + 'n");'
    assert patch_text.count(expected) == 2
    verify_patch_applies(patch_text)
    print("Samba null share-name diagnostic patch application: PASS")


if __name__ == "__main__":
    main()
