#!/usr/bin/env python3
"""Source contract for the strict MiniUPnP permission-line parser."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/upnppermissions.c").read_text()
RUNNER = (ROOT / "scripts/test_miniupnpd_permission_parser.py").read_text()


def function_body(source: str, marker: str) -> str:
    start = source.find(marker)
    assert start >= 0, f"missing production source marker: {marker}"
    brace = source.find("{", start + len(marker))
    assert brace >= 0
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:index]
    raise AssertionError(f"unterminated function: {marker}")


ports = function_body(
    SOURCE,
    "permission_parse_port_range(const char *token, u_short *minimum,",
)
assert "strtoul(token, &end, 10)" in ports
assert "errno == ERANGE" in ports
assert "low > 65535" in ports
assert "high > 65535" in ports
assert "low > high" in ports
address = function_body(
    SOURCE,
    "permission_parse_address(char *token, struct in_addr *address,",
)
assert "prefix > 32" in address
assert "end == mask_text" in address
assert "0xffffffffu << (32 - prefix)" in address
parser = function_body(SOURCE, "read_permission_line(struct upnpperm *perm, char *line)")
assert 'strcmp(token, "allow") == 0' in parser
assert 'strcmp(token, "deny") == 0' in parser
assert "permission_parse_port_range" in parser
assert "permission_parse_address" in parser
assert "permission_next_token(&cursor, &token) == 0" in parser
for name in (
    "test_documented_permission_rules",
    "test_dotted_mask_and_whitespace",
    "test_rejects_overflow_and_out_of_range_fields",
    "test_rejects_malformed_ranges_and_tokens",
    "test_non_ascii_bytes_are_safe_for_ctype",
    "test_rejects_null_arguments_and_trailing_garbage",
):
    assert name in RUNNER

print("MiniUPnP UPnP permission parser source contract: PASS")
