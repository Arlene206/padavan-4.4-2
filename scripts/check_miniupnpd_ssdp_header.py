#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
SOURCE = (BASE / "minissdp.c").read_text()
POLICY = (BASE / "miniupnpd_ssdp_header_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_ssdp_header_policy_test.c").read_text()
WORKFLOW = Path(".github/workflows/miniupnpd-ssdp-header-policy.yml").read_text()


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


process = function_body(
    SOURCE, "ProcessSSDPData(int s, const char *bufr, int n,"
)
assert '#include "miniupnpd_ssdp_header_policy.h"' in SOURCE
assert "if (bufr == NULL || n < 8)" in process
assert process.index("if (bufr == NULL || n < 8)") < process.index('memcmp(bufr, "NOTIFY", 6)')
assert process.index("if (bufr == NULL || n < 8)") < process.index('memcmp(bufr, "M-SEARCH", 8)')
assert "packet_end = bufr + n;" in process
assert "miniupnpd_ssdp_find_crlf_line(" in process
assert "static inline int\nminiupnpd_ssdp_find_crlf_line" in POLICY
assert "(size_t)(end - cursor) < 2" in POLICY
assert "cursor[1] != " in POLICY
assert "int headers_complete = 0;" in process
assert "headers_complete = 1;" in process
assert "if (!headers_complete)" in process
assert process.index("if (!headers_complete)") < process.index("if(st && (st_len > 0))")
assert "line_length = (int)(line_end - line_start);" in process
assert "miniupnpd_ssdp_parse_positive_decimal_field(" in process
assert "miniupnpd_ssdp_type_version_matches(" in process
assert "miniupnpd_ssdp_is_search_request_line(" in process
assert "miniupnpd_ssdp_header_seen_once(&man_seen)" in process
assert "miniupnpd_ssdp_header_seen_once(&mx_seen)" in process
assert "miniupnpd_ssdp_header_seen_once(&st_seen)" in process
assert process.index("int version_offset;") < process.index("miniupnpd_ssdp_header_seen_once(&st_seen)")
assert process.index("const char *mx;") < process.index("miniupnpd_ssdp_header_seen_once(&mx_seen)")
assert process.index("const char *man;") < process.index("miniupnpd_ssdp_header_seen_once(&man_seen)")
assert "miniupnpd_ssdp_header_seen_once(&host_seen)" in process
assert "miniupnpd_ssdp_header_value_is_visible(" in process
assert "if (!host_seen || !man_seen || !mx_seen || !st_seen)" in process
assert "miniupnpd_ssdp_msearch_body_is_empty(" in process
assert "(size_t)(packet_end - (line_end + 2))" in process
assert "if (!man_seen || !mx_seen || !st_seen)" in process
assert process.index("miniupnpd_ssdp_is_search_request_line(") < process.index("line_start = line_end + 2")
assert "st + version_offset" in process
assert "miniupnpd_ssdp_parse_positive_decimal_field(" in process
assert "mx_value = -1" in process
assert "#ifdef UPNP_STRICT\n\t\tmx_value = miniupnpd_ssdp_normalize_mx_value(mx_value, 1);\n\t\tif (mx_value < 0)" in process
assert "#elif defined(DELAY_MSEARCH_RESPONSE)\n\t\tmx_value = miniupnpd_ssdp_normalize_mx_value(mx_value, 0);\n#endif" in process
assert process.index("miniupnpd_ssdp_normalize_mx_value") < process.index("if(st && (st_len > 0))")
assert "man_len != 15 || memcmp(man," in process
assert "atoi(" not in process
for unsafe in (
    "while((*st", "while((*mx", "while((*man",
    "st[st_len]", "mx[mx_len]", "man[man_len]",
    "strncmp(man,",
):
    assert unsafe not in process, unsafe

for token in (
    "text[i] < '0' || text[i] > '9'",
    "result > ((unsigned int)INT_MAX - digit) / 10U",
    "*value = (int)result",
):
    assert token in POLICY
for marker in (
    "test_bounded_decimal_fields",
    "test_invalid_and_overflowing_decimal_fields",
    "test_positive_mx_policy_rejects_zero",
    "test_positive_service_version_rejects_zero",
    "test_type_version_match_policy",
    "miniupnpd_ssdp_type_version_matches",
    "test_strict_search_request_line",
    "test_required_header_seen_once",
    "miniupnpd_ssdp_is_search_request_line",
    "miniupnpd_ssdp_header_seen_once",
    "test_required_host_value",
    "miniupnpd_ssdp_header_value_is_visible",
    "test_msearch_body_must_be_empty",
    "miniupnpd_ssdp_msearch_body_is_empty",
    "test_mx_value_policy",
    "test_crlf_line_framing",
    "miniupnpd_ssdp_find_crlf_line",
    "miniupnpd_ssdp_normalize_mx_value",
    "test_int_maximum_is_accepted",
    "PASS: MiniUPnP SSDP bounded header decimal policy",
):
    assert marker in TEST

before_pr = WORKFLOW.split("  pull_request:", 1)[0]
pr_section = WORKFLOW.split("  pull_request:", 1)[1].split("permissions:", 1)[0]


def watched_paths(section):
    return tuple(
        line.strip()[3:-1]
        for line in section.splitlines()
        if line.strip().startswith('- "')
    )


push_paths = watched_paths(before_pr)
pr_paths = watched_paths(pr_section)
assert push_paths == pr_paths
for path in (
    ".github/workflows/miniupnpd-ssdp-header-policy.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/minissdp.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_ssdp_header_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_ssdp_header_policy_test.c",
    "scripts/check_miniupnpd_ssdp_header.py",
    "dev_log.md",
):
    assert push_paths.count(path) == 1

print("PASS: MiniUPnP SSDP header bounds and source-trigger contract")
