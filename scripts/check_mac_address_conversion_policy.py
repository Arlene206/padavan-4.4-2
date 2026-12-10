#!/usr/bin/env python3
"""Ensure mac_conv2() validates the source MAC before converting it."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    source = (ROOT / "trunk/user/rc/src/common_ex.c").read_text(encoding="utf-8")
    workflow = (ROOT / ".github/workflows/mac-address-conversion.yml").read_text(encoding="utf-8")
    body = function_body(source, "mac_conv2(const char *mac_nvkey, int idx, char *buf)")
    compact_body = function_body(source, "mac_conv(const char *mac_nvkey, int idx, char *buf)")

    assert '#include "mac_address_conversion_policy.h"' in source
    assert "mac_address_compact_text_conversion_allowed(mac)" in compact_body
    assert compact_body.index("mac_address_compact_text_conversion_allowed(mac)") < compact_body.index("for (i = 0")
    assert "strlen(mac) == 12" not in compact_body
    assert "strcasecmp(buf," not in compact_body and "strcmp(buf," not in compact_body
    assert "mac_address_text_conversion_allowed(mac)" in body
    policy = (ROOT / "trunk/user/rc/src/mac_address_conversion_policy.h").read_text(encoding="utf-8")
    assert "address[i] != ':'" in policy
    assert "mac_address_text_is_hex_digit" in policy
    assert body.index("mac_address_text_conversion_allowed(mac)") < body.index("for(i = 0")
    assert "strcasecmp(buf," not in body and "strcmp(buf," not in body
    assert "trunk/user/rc/src/tests/mac_address_conversion_policy.c" in workflow

    print("mac_conv/mac_conv2 validate raw and colon-form MACs before conversion: PASS")


if __name__ == "__main__":
    main()
