#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
SOURCE = (BASE / "upnppermissions.c").read_text()
POLICY = (BASE / "upnppermissions_parse_policy.h").read_text()
TEST = (BASE / "tests/upnppermissions_parse_test.c").read_text()
OPTIONS = (BASE / "options.c").read_text()
WORKFLOW = Path(".github/workflows/miniupnpd-config-line-policy.yml").read_text()


def function_body(source, marker):
    start = source.find(marker)
    assert start >= 0, f"missing source marker: {marker}"
    brace = source.find("{", start + len(marker))
    assert brace >= 0, f"missing function body: {marker}"
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError(f"unterminated function: {marker}")


reader = function_body(SOURCE, "read_permission_line(struct upnpperm * perm,")
match_rule = function_body(SOURCE, "static int\nmatch_permission(")
permission_gate = function_body(SOURCE, "check_upnp_rule_against_permissions(")
assert ("eport < perm->eport_min" in match_rule and
        "perm->eport_max < eport" in match_rule and
        "iport < perm->iport_min" in match_rule and
        "perm->iport_max < iport" in match_rule and
        "address.s_addr & perm->mask.s_addr" in match_rule), \
       "the permission matcher must retain port and address filtering"
assert ("match_permission(permary + i, eport, address, iport)" in permission_gate and
        "return (permary[i].type == UPNPPERM_ALLOW);" in permission_gate and
        "return 1;" in permission_gate), \
       "the production permission enforcement entry point and default-accept behavior must remain linked"
assert "write_permlist(" in SOURCE, \
       "the optional miniupnpdctl permission-list export must remain in the translation unit"
assert '#include "upnppermissions.h"' in SOURCE
assert '#include "upnppermissions_parse_policy.h"' in SOURCE
assert "upnppermissions_parse_policy_line(perm, p)" in reader
for unsafe in ("atoi(", "isspace(*", "isdigit(*", "while(isspace(", "while(isdigit("):
    assert unsafe not in reader, f"legacy unsafe parser expression remains: {unsafe}"

policy_code = POLICY
assert "upnppermissions_parse_uint(&p, 65535U" in policy_code
assert "&mask_cursor, 32U, &prefix" in policy_code
assert "isspace((unsigned char)" in policy_code
assert "upnppermissions_ipv4_text_valid" in policy_code
assert "parsed.mask.s_addr = prefix == 0" in policy_code
assert "strchr(mask_text, '/') != NULL" in policy_code
assert "*perm = parsed;" in policy_code
assert "atoi(" not in policy_code
assert "isspace(*" not in policy_code
assert "isdigit(*" not in policy_code

caller = function_body(OPTIONS, "readoptionsfile(const char * fname)")
assert "read_permission_line(upnppermlist + num_upnpperm, name)" in caller
assert "num_upnpperm++;" in caller
assert "parsing error file %s line %d" in caller

for marker in (
    "test_valid_permission_forms",
    "test_invalid_port_values_and_ranges",
    "test_invalid_prefix_and_address_values",
    "test_invalid_keyword_delimiters_and_trailing_input",
    "test_high_bit_bytes_are_safe",
    "expect_invalid_without_publication",
    "PASS: MiniUPnP permission parser rejects malformed numeric and token input",
):
    assert marker in TEST

for section_name, section in (
    ("push", WORKFLOW.split("  pull_request:", 1)[0]),
    ("pull_request", WORKFLOW.split("  pull_request:", 1)[1].split("permissions:", 1)[0]),
):
    for path in (
        f"{BASE}/upnppermissions.c",
        f"{BASE}/upnppermissions_parse_policy.h",
        f"{BASE}/tests/upnppermissions_parse_test.c",
        "scripts/check_upnppermissions_parser.py",
        ".github/workflows/miniupnpd-config-line-policy.yml",
        "dev_log.md",
    ):
        assert path in section, f"{section_name} path filter missing {path}"

assert "Compile GNU89 ASan/UBSan permission parser regression" in WORKFLOW
assert "Run permission parser regression" in WORKFLOW
assert "python3 scripts/check_upnppermissions_parser.py" in WORKFLOW

print("PASS: MiniUPnP permission parser source and caller contract")

assert "scripts/test_miniupnpd_permission_parser.py" not in WORKFLOW
