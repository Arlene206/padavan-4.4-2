#!/usr/bin/env python3
"""Guard and exercise the Samba 3.6 TSocket numeric-service port patch."""

import re
import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "503-fix-tsocket-service-port-format.patch"
)
TEST = Path("trunk/user/samba36/tests/tsocket_port_format.c")

OLD_LINE = '\tsnprintf(port_str, sizeof(port_str) - 1, "%u", port);'
NEW_LINE = '\tsnprintf(port_str, sizeof(port_str), "%u", port);'


def validate_single_line_hunk(patch: str) -> None:
    lines = patch.splitlines()
    headers = [
        (index, re.match(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", line))
        for index, line in enumerate(lines)
    ]
    hunks = [(index, match) for index, match in headers if match is not None]
    assert len(hunks) == 1, f"expected one source hunk, found {len(hunks)}"

    index, match = hunks[0]
    assert int(match.group(2) or "1") == 1
    assert int(match.group(4) or "1") == 1
    body = lines[index + 1:]
    assert body == ["-" + OLD_LINE, "+" + NEW_LINE], (
        "use a context-free one-line hunk so unrelated vendor context cannot "
        "prevent the production fix from applying"
    )


def verify_patch_applies(patch: str) -> None:
    # Exercise GNU patch against the exact source line and path. The full
    # firmware build then validates this patch against the vendored tarball.
    with tempfile.TemporaryDirectory(prefix="samba-tsocket-patch-") as tmp:
        source = Path(tmp) / "lib/tsocket/tsocket_bsd.c"
        source.parent.mkdir(parents=True)
        fixture = ["/* unrelated source context */"] * 385 + [OLD_LINE]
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
        assert result[385] == NEW_LINE


def main() -> None:
    patch = PATCH.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")

    assert "--- a/lib/tsocket/tsocket_bsd.c" in patch
    assert "char port_str[6];" in test
    assert OLD_LINE in patch
    assert NEW_LINE in patch
    assert "uint16_t port" in test
    assert "getaddrinfo(" in test
    for boundary in ("9999", "10000", "49152", "65535"):
        assert boundary in test

    validate_single_line_hunk(patch)
    verify_patch_applies(patch)
    print("Samba TSocket patch application and uint16 regression contract: PASS")


if __name__ == "__main__":
    main()
