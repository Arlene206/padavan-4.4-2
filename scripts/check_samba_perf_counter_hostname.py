#!/usr/bin/env python3
"""Check Samba 3.6.25 perf-counter hostname allocation patch."""

import re
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "505-fix-perf-counter-system-name-buffer.patch"
)


def validate_hunks(patch: str) -> None:
    lines = patch.splitlines()
    hunk_count = 0
    for index, line in enumerate(lines):
        match = re.match(
            r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@",
            line,
        )
        if match is None:
            continue

        hunk_count += 1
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

    assert hunk_count == 1, f"expected one source hunk, found {hunk_count}"


def main() -> None:
    patch = PATCH.read_text(encoding="utf-8")
    assert "--- a/source3/registry/reg_perfcount.c" in patch
    assert "-\tmemset(temp, 0, sizeof(*temp));" in patch
    assert (
        "-\trpcstr_push((void *)temp, global_myname(), "
        "sizeof(temp), STR_TERMINATE);"
    ) in patch
    assert "+\tTALLOC_FREE(temp);" in patch
    assert (
        "+\tif (rpcstr_push_talloc(mem_ctx, &temp, global_myname()) == -1 ||"
        in patch
    )
    assert "+\t    !temp) {" in patch
    assert (
        "+\tblock->SystemNameLength = "
        "(strlen_w(temp) * sizeof(*temp)) + sizeof(*temp);"
    ) in patch
    assert "memcpy(block->data, temp, block->SystemNameLength);" in patch

    added = "\n".join(line[1:] for line in patch.splitlines() if line.startswith("+"))
    assert "sizeof(temp)" not in added
    assert "rpcstr_push((void *)temp" not in added
    validate_hunks(patch)
    print("Samba perf-counter hostname allocation patch contract: PASS")


if __name__ == "__main__":
    main()
