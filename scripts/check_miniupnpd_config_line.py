#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/miniupnpd/miniupnpd-2.x")
OPTIONS = (BASE / "options.c").read_text()
POLICY = (BASE / "miniupnpd_config_line_policy.h").read_text()
TEST = (BASE / "tests/miniupnpd_config_line_policy_test.c").read_text()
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


reader = function_body(OPTIONS, "readoptionsfile(const char * fname)")
assert '#include "miniupnpd_config_line_policy.h"' in OPTIONS
assert "miniupnpd_config_trim_right(buffer, buffer + strlen(buffer));" in reader
assert "name = miniupnpd_config_skip_space(buffer);" in reader
assert "miniupnpd_config_trim_right(name, equals);" in reader
assert "value = miniupnpd_config_skip_space(equals + 1);" in reader
for unsafe in ("t--;", "equals-1", "isspace(*name)", "isspace(*value)", "isspace(*t)"):
    assert unsafe not in reader

assert "isspace((unsigned char)*text)" in POLICY
assert "isspace((unsigned char)end[-1])" in POLICY
read_line = function_body(POLICY, "miniupnpd_config_read_line(FILE *stream, char *buffer, int size)")
assert "fgetc(stream)" in read_line
assert "if (next == '\\n' || next == EOF)" in read_line
assert "if (next == '\\0')" in read_line
assert "embedded_nul = 1;" in read_line
assert "return -3;" in read_line
assert "return -2;" in read_line
assert "miniupnpd_config_read_line(hfile, buffer, sizeof(buffer))" in reader
assert "line_status < 0" in reader
finish_stream = function_body(POLICY, "miniupnpd_config_finish_stream(FILE *stream)")
assert "ferror(stream)" in finish_stream
assert "fclose(stream)" in finish_stream
assert "miniupnpd_config_finish_stream(hfile)" in reader
assert "freeoptions();" in reader
assert "allocation_failed = 0;" in reader
for allocation in (
    "realloc(upnppermlist",
    "realloc(dscp_values_list",
    "realloc(ary_options",
    "realloc(string_repo,",
):
    start = reader.find(allocation)
    assert start >= 0, allocation
    failure = reader.find("if(tmp == NULL)", start)
    alternate = reader.find("else", failure)
    assert failure >= 0 and alternate > failure
    assert "allocation_failed = 1;" in reader[failure:alternate]
    assert "break;" in reader[failure:alternate]
assert "stream_status != 0 || allocation_failed" in reader
assert "while (end > begin" in POLICY
for marker in (
    "test_empty_and_all_whitespace_lines",
    "test_key_value_whitespace_and_empty_key",
    "test_high_bit_bytes_are_safe_for_ctype",
    "test_config_read_line_handles_normal_and_final_lines",
    "test_config_read_line_accepts_exact_buffer_boundary",
    "test_config_read_line_rejects_and_drains_overlong_input",
    "test_config_read_line_reports_io_error",
    "test_config_read_line_rejects_embedded_nul",
"test_config_read_line_rejects_invalid_arguments",
    "test_config_stream_finish_accepts_clean_eof",
    "test_config_stream_finish_rejects_read_error",
    "test_config_stream_finish_rejects_close_error",
    "test_config_stream_finish_rejects_null_stream",
    "PASS: MiniUPnP config whitespace and pointer-boundary policy",
):
    assert marker in TEST

before_pr = WORKFLOW.split("  pull_request:", 1)[0]
pr_and_rest = WORKFLOW.split("  pull_request:", 1)
assert len(pr_and_rest) == 2
pr_section = pr_and_rest[1].split("  workflow_dispatch:", 1)[0]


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
    ".github/workflows/miniupnpd-config-line-policy.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/options.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_config_line_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_config_line_policy_test.c",
    "scripts/check_miniupnpd_config_line.py",
    "dev_log.md",
):
    assert push_paths.count(path) == 1

print("PASS: MiniUPnP options parser whitespace and source-trigger contract")
