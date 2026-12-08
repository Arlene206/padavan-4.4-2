#!/usr/bin/env python3
"""Keep first-party RC code on the status-bearing router/AP mode API."""

from pathlib import Path
import re

ROOTS = (
    Path("trunk/user/rc/src"),
    Path("trunk/user/shared/src"),
)
LEGACY_CALL = re.compile(r"\bget_ap_mode\s*\(\s*\)")


def without_comments(source: str) -> str:
    """Mask C comments without mistaking comment markers inside literals."""
    output = list(source)
    index = 0
    state = "code"
    quote = ""
    escaped = False

    while index < len(source):
        current = source[index]
        following = source[index + 1] if index + 1 < len(source) else ""

        if state == "code":
            if current == "/" and following == "*":
                output[index] = output[index + 1] = " "
                index += 2
                state = "block"
                continue
            if current == "/" and following == "/":
                output[index] = output[index + 1] = " "
                index += 2
                state = "line"
                continue
            if current in ('"', "'"):
                state = "literal"
                quote = current
                escaped = False
        elif state == "block":
            if current == "*" and following == "/":
                output[index] = output[index + 1] = " "
                index += 2
                state = "code"
                continue
            if current != "\n":
                output[index] = " "
        elif state == "line":
            if current == "\n":
                state = "code"
            else:
                output[index] = " "
        else:
            if escaped:
                escaped = False
            elif current == "\\":
                escaped = True
            elif current == quote:
                state = "code"

        index += 1

    return "".join(output)


def main() -> None:
    violations = []
    for root in ROOTS:
        for pattern in ("*.c", "*.h"):
            for path in sorted(root.rglob(pattern)):
                source = without_comments(path.read_text())
                for match in LEGACY_CALL.finditer(source):
                    line = source.count("\n", 0, match.start()) + 1
                    violations.append(f"{path}:{line}: use get_ap_mode_status()")

    assert not violations, (
        "Lossy get_ap_mode() call sites remain in first-party RC sources:\n"
        + "\n".join(violations)
    )

    implementation = Path("trunk/user/shared/src/netutils.c").read_text()
    assert "get_ap_mode_status(&is_ap_mode)" in implementation
    assert "rc_ap_mode_read_legacy_fallback(status, is_ap_mode)" in implementation
    print("Checked AP/router mode consumers use the status-bearing API: PASS")


if __name__ == "__main__":
    main()
