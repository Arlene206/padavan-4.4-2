#!/usr/bin/env python3
import re
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
SOAP = (BASE / "upnpsoap.c").read_text()
REDIRECT = (BASE / "upnpredirect.c").read_text()
POLICY = (BASE / "miniupnpd_text_policy.h").read_text()
LEASE_TIME_POLICY = (BASE / "miniupnpd_lease_time_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_text_policy_test.c").read_text()
WORKFLOW = Path(".github/workflows/miniupnpd-text-input-policy.yml").read_text()


def function_body(source, marker):
    start = source.find(marker)
    assert start >= 0, f"missing function marker: {marker}"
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


lease_loader = function_body(REDIRECT, "int\nreload_from_lease_file()")
assert '#include "miniupnpd_lease_time_policy.h"' in REDIRECT
expiry_wrapper = function_body(REDIRECT, "miniupnpd_set_lease_expiry(unsigned int leaseduration")
remaining_wrapper = function_body(REDIRECT, "miniupnpd_get_lease_remaining(unsigned int timestamp")
assert "miniupnpd_lease_expiry_from_time(" in expiry_wrapper
assert "miniupnpd_lease_remaining_from_time(" in remaining_wrapper
assert expiry_wrapper.index("errno = 0;") < expiry_wrapper.index("current_time = time(NULL);")
assert remaining_wrapper.index("errno = 0;") < remaining_wrapper.index("current_time = time(NULL);")
assert "miniupnpd_lease_time_is_valid" in LEASE_TIME_POLICY
assert "now_value > (unsigned long long)UINT_MAX" in LEASE_TIME_POLICY
redirect_create = function_body(REDIRECT, "upnp_redirect(const char * rhost")
assert redirect_create.count("miniupnpd_set_lease_expiry(leaseduration, &timestamp)") == 2
specific_info = function_body(REDIRECT, "upnp_get_redirection_infos(unsigned short eport")
indexed_info = function_body(REDIRECT, "upnp_get_redirection_infos_by_index(int index")
assert "miniupnpd_get_lease_remaining(timestamp, leaseduration)" in specific_info
assert "miniupnpd_get_lease_remaining(timestamp, leaseduration)" in indexed_info
assert "time_t current_time;" not in specific_info
assert "time_t current_time;" not in indexed_info
rule_cleanup = function_body(REDIRECT, "get_upnp_rules_state_list(int max_rules_number_target)")
assert "miniupnpd_lease_time_is_valid(current_time)" in rule_cleanup
assert rule_cleanup.index("miniupnpd_lease_time_is_valid(current_time)") < rule_cleanup.index("while(get_redirect_rule_by_index(")

rule_cleanup = function_body(REDIRECT, "get_upnp_rules_state_list(int max_rules_number_target)")
assert "errno = 0;" in rule_cleanup
assert "current_time = time(NULL);" in rule_cleanup
clock_guard = rule_cleanup.index("if (!miniupnpd_lease_time_is_valid(current_time))")
rule_scan = rule_cleanup.index("while(get_redirect_rule_by_index(")
assert rule_cleanup.index("errno = 0;") < rule_cleanup.index("current_time = time(NULL);") < clock_guard < rule_scan
clock_failure = rule_cleanup[clock_guard:rule_scan]
assert "saved_errno = errno ? errno : EIO;" in clock_failure
assert "could not read system time; skipping UPnP rule cleanup" in clock_failure
assert "free(tmp);" in clock_failure
assert "nextruletoclean_timestamp = 0;" in clock_failure
assert "errno = saved_errno;" in clock_failure
assert "return 0;" in clock_failure
assert '#include "miniupnpd_text_policy.h"' in SOAP
assert '#include "miniupnpd_text_policy.h"' in REDIRECT
assert "miniupnpd_safe_isspace(rem_host[0])" in SOAP
assert "while(isspace(rem_host[0]))" not in SOAP
assert "miniupnpd_trim_delimited_text(" in lease_loader
assert "miniupnpd_text_read_bounded_line(" in lease_loader
assert "current_time = time(NULL);" in lease_loader
assert "miniupnpd_text_time_value_is_valid(current_time)" in lease_loader
assert lease_loader.index("miniupnpd_text_time_value_is_valid(current_time)") < lease_loader.index("if(unlink(lease_file) < 0)")
assert "could not read system time before lease replay" in lease_loader
assert "miniupnpd_text_time_value_is_valid" in POLICY
assert "miniupnpd_text_parse_positive_uint_field(" in lease_loader
assert "miniupnpd_text_parse_uint_field(" in lease_loader
assert "USHRT_MAX" in lease_loader
assert "UINT_MAX" in lease_loader
assert "strcasecmp(proto, \"TCP\")" in lease_loader
assert "strcasecmp(proto, \"UDP\")" in lease_loader
assert re.search(r"(?<![A-Za-z0-9_])atoi\s*\(", lease_loader) is None
assert "strtoul(" not in lease_loader
assert "MINIUPNPD_TEXT_LINE_INVALID" in lease_loader
assert "MINIUPNPD_TEXT_LINE_ERROR" in lease_loader
assert "ignoring overlong or NUL-containing lease file record" in lease_loader
assert "miniupnpd_text_read_bounded_line" in POLICY
assert "miniupnpd_text_parse_uint_field" in POLICY
assert "digit > maximum" in POLICY
assert "if (ch == '\\0')" in POLICY
assert "if (ch == '\\n')" in POLICY
assert "while ((ch = fgetc(stream)) != EOF)" in POLICY
assert "line, sizeof(line), (size_t)(desc - line)" in lease_loader
assert "if (desc == NULL)" in lease_loader
for unsafe in ("while(*(p+1))", "isspace(*desc)", "isspace(*p)"):
    assert unsafe not in lease_loader

assert "isspace((unsigned char)value)" in POLICY
assert "while (end < capacity && buffer[end] != '\\0')" in POLICY
assert "if (end == capacity)" in POLICY
assert "buffer[--end] = '\\0'" in POLICY
for marker in (
    "test_safe_ctype_for_network_and_file_bytes",
    "test_trim_delimited_text_with_leading_and_trailing_space",
    "test_nonzero_field_offset_after_delimiter",
"test_empty_field_at_last_buffer_byte_never_reads_past_end",
    "test_whitespace_only_and_high_bit_fields",
    "test_missing_terminator_and_invalid_offsets_are_rejected",
    "test_bounded_lease_line_reader",
    "test_lease_numeric_fields_are_strict_and_bounded",
    "test_time_error_sentinel_is_rejected",
    "test_lease_expiry_time_policy",
    "test_lease_remaining_time_policy",
    "miniupnpd_lease_expiry_from_time",
    "miniupnpd_lease_remaining_from_time",
    "miniupnpd_text_time_value_is_valid",
    "miniupnpd_text_parse_uint_field",
    "miniupnpd_text_parse_positive_uint_field",
    "miniupnpd_text_read_bounded_line",
    "MINIUPNPD_TEXT_LINE_INVALID",
    "PASS: MiniUPnP bounded text trimming and ctype input policy",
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
    ".github/workflows/miniupnpd-text-input-policy.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpsoap.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpredirect.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_text_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_lease_time_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_text_policy_test.c",
    "scripts/check_miniupnpd_text_policy.py",
    "dev_log.md",
):
    assert push_paths.count(path) == 1

print("PASS: MiniUPnP network/lease text input source contract")
