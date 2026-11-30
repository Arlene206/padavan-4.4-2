#!/usr/bin/env python3
"""Require NAT table output to use a pipe instead of a predictable /tmp file."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/httpd/src/ralink.c"
POLICY = ROOT / "trunk/user/httpd/src/httpd_command_stream_policy.h"
TEST = ROOT / "trunk/user/httpd/src/tests/httpd_command_stream_policy.c"
WORKFLOW = ROOT / ".github/workflows/httpd-dnsmasq-lease-file.yml"

source = SOURCE.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
workflow = WORKFLOW.read_text(encoding="utf-8")

assert '#include "httpd_command_stream_policy.h"' in source
start = source.index("int\nej_nat_table(int eid, webs_t wp, int argc, char **argv)")
end = source.index("\nint\nej_route_table", start)
nat = source[start:end]
assert 'httpd_command_stream_open("iptables -t nat -nxL")' in nat
assert "httpd_command_stream_close(fp)" in nat
assert "/tmp/nat.log" not in nat
assert "_eval(" not in nat
assert "fopen(" not in nat
assert "logmessage(SYSLOG_ID_HTTPD," in nat

assert 'popen(command, "r")' in policy
assert "pclose(stream)" in policy
assert "if (!command || !command[0])" in policy
assert "if (!stream)" in policy

for token in (
    "test_command_output_is_read_from_pipe",
    "test_child_failure_status_is_preserved",
    "test_invalid_commands_and_streams_are_rejected",
    "WEXITSTATUS(status) == 7",
):
    assert token in test, token

for path in (
    ".github/workflows/httpd-dnsmasq-lease-file.yml",
    "trunk/user/httpd/src/ralink.c",
    "trunk/user/httpd/src/httpd_command_stream_policy.h",
    "trunk/user/httpd/src/tests/httpd_command_stream_policy.c",
    "scripts/check_httpd_nat_table_capture.py",
):
    push = workflow.split("  pull_request:", 1)[0]
    pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
    assert push.count('"' + path + '"') == 1, ("push", path)
    assert pr.count('"' + path + '"') == 1, ("pull_request", path)

assert "httpd_command_stream_policy.c" in workflow
assert "check_httpd_nat_table_capture.py" in workflow
print("HTTPD NAT table command uses a pipe, not a shared-/tmp redirection: PASS")
