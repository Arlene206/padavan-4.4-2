#!/usr/bin/env python3
"""Check strict fail-closed parsing of MULTIPLE_EXTERNAL_IP LAN addresses."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c").read_text()
RUNNER = (ROOT / "scripts/test_miniupnpd_lanaddr_parser.py").read_text()


def body(source: str, marker: str) -> str:
    start = source.find(marker)
    assert start >= 0, "missing production parser"
    brace = source.find("{", start)
    depth = 0
    state = "code"
    escaped = False
    index = brace
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and nxt == "/":
                state = "code"
                index += 1
        elif state in ("string", "char"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        else:
            if char == "/" and nxt == "/":
                state = "line"
                index += 1
            elif char == "/" and nxt == "*":
                state = "block"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:index]
        index += 1
    raise AssertionError("unterminated production parser")


parser = body(SOURCE, "parselanaddr(struct lan_addr_s * lan_addr, const char * str)")
compact = "".join(parser.split())
assert "while(*p&&*p!='/'&&!isspace((unsignedchar)*p))" in compact
assert "if(!isdigit((unsignedchar)str[0])" in compact
assert "while(*p&&isdigit((unsignedchar)*p))" in compact
assert "while(*p&&(*p=='.'||isdigit((unsignedchar)*p)))" in compact
assert "while(p[n]&&!isspace((unsignedchar)p[n]))" in compact
assert "if(n>(int)sizeof(lan_addr->ext_ip_str)-1)gotoparselan_error;" in compact
assert "if(p==q)gotoparselan_error;" in compact
assert "nbits>(32u-value)/10u" in compact
assert "Legacy single-address syntax has no trailing optional fields." in parser
assert "while(*p&&isspace((unsignedchar)*p))p++;if(*p)gotoparselan_error;" in compact
assert "atoi(q)" not in compact
assert "NO_MULTI_C_TESTS" in RUNNER
assert "test_valid_cidr_and_dotted_masks_are_preserved" in RUNNER
assert "test_malformed_cidr_prefixes_and_suffixes_are_rejected" in RUNNER
assert "if(!inet_aton(lan_addr->ext_ip_str,&lan_addr->ext_ip_addr))" in compact
assert "p+=n;" in compact
assert "if(*p)gotoparselan_error;" in compact
for case in (
    "test_valid_external_ipv4_is_parsed",
    "test_missing_optional_external_ipv4_remains_empty",
    "test_invalid_external_ipv4_is_rejected",
    "test_oversized_external_ipv4_is_rejected",
    "test_unexpected_trailing_token_is_rejected",
    "test_high_bit_lan_prefix_byte_is_safe_for_ctype",
    "test_high_bit_mask_byte_is_safe_for_ctype",
    "test_high_bit_external_byte_is_safe_for_ctype",
):
    assert case in RUNNER, case

print("MiniUPnP multi-external LAN parser fail-closed contract: PASS")
