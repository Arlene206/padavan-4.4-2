#!/usr/bin/env python3
"""Guard the Samba HMAC-SHA256 API patch and validate its unified-diff hunks."""

import re
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "504-fix-hmacsha256-digest-contract.patch"
)


def validate_hunks(patch: str) -> None:
    lines = patch.splitlines()
    for index, line in enumerate(lines):
        match = re.match(
            r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@",
            line,
        )
        if match is None:
            continue

        expected_old = int(match.group(2) or "1")
        expected_new = int(match.group(4) or "1")
        actual_old = 0
        actual_new = 0

        for body in lines[index + 1:]:
            if body.startswith("@@ ") or body.startswith("--- ") or body.startswith("+++ "):
                break
            if body.startswith(" "):
                actual_old += 1
                actual_new += 1
            elif body.startswith("-"):
                actual_old += 1
            elif body.startswith("+"):
                actual_new += 1
            elif body.startswith("\\"):
                continue
            else:
                raise AssertionError(f"invalid unified-diff line: {body!r}")

        assert actual_old == expected_old, (
            f"hunk old-line count mismatch: expected {expected_old}, got {actual_old}"
        )
        assert actual_new == expected_new, (
            f"hunk new-line count mismatch: expected {expected_new}, got {actual_new}"
        )


def main() -> None:
    patch = PATCH.read_text(encoding="utf-8")
    guard = " #ifndef _HMAC_SHA256_H\n+#define _HMAC_SHA256_H"
    old = "-void hmac_sha256_final(uint8_t digest[20], struct HMACSHA256Context *ctx);"
    new = (
        "+void hmac_sha256_final("
        "uint8_t digest[SHA256_DIGEST_LENGTH], "
        "struct HMACSHA256Context *ctx);"
    )
    assert "--- a/lib/crypto/hmacsha256.h" in patch
    assert guard in patch, "HMAC-SHA256 header guard must define its macro"
    assert old in patch
    assert new in patch
    validate_hunks(patch)
    print("Samba HMAC-SHA256 patch contract: PASS")


if __name__ == "__main__":
    main()
