#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
dhcpd = (BASE / "dhcpd.c").read_text()
policy = (BASE / "udhcp_server_select_policy.h").read_text()
test = (BASE / "tests/udhcp_server_select_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-server-select-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

assert '#include "udhcp_server_select_policy.h"' in dhcpd
fdset = dhcpd.index("max_sock = udhcp_sp_fd_set(&rfds, server_socket)")
select_call = dhcpd.index("retval = select(", fdset)
interrupt = dhcpd.index(
    "udhcp_server_select_interrupted(retval, errno)", select_call
)
fatal = dhcpd.index("udhcp_server_select_requires_shutdown(retval, errno)", interrupt)
error_log = dhcpd.index('bb_perror_msg("select failed; stopping DHCP server")', fatal)
persist = dhcpd.index("write_leases();", error_log)
nonzero_exit = dhcpd.index("retval = 1;", persist)
exit_path = dhcpd.index("goto ret;", nonzero_exit)
signal_read = dhcpd.index("switch (udhcp_sp_read(&rfds))", fatal)
assert fdset < select_call < interrupt < fatal < error_log < persist < nonzero_exit < exit_path < signal_read
assert "if (retval < 0 && udhcp_server_select_interrupted(retval, errno))\n\t\t\tcontinue;" in dhcpd
assert "if (retval < 0 && errno != EINTR)" not in dhcpd
assert 'log1("Error on select");' not in dhcpd
assert "return select_result < 0 && error_number == EINTR;" in policy
assert "return select_result < 0 && error_number != EINTR;" in policy

for token in (
    "test_only_interrupted_select_requests_a_fresh_wait",
    "udhcp_server_select_interrupted(-1, EINTR)",
    "udhcp_server_select_interrupted(-1, EIO)",
    "udhcp_server_select_interrupted(0, EINTR)",
    "udhcp_server_select_interrupted(1, EINTR)",
    "test_fatal_select_failure_requires_shutdown",
    "udhcp_server_select_requires_shutdown(-1, EBADF)",
    "udhcp_server_select_requires_shutdown(-1, EIO)",
    "udhcp_server_select_requires_shutdown(-1, EINTR)",
):
    assert token in test

expected = (
    ".github/workflows/udhcp-server-select-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpd.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_server_select_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_server_select_policy.c",
    "scripts/check_udhcp_server_select_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing/duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing/duplicate PR path", path)
assert xy_workflow.count('"' + expected[1] + '"') == 1

print("DHCP server select/self-pipe integration contract: PASS")
