#!/usr/bin/env python3
"""Check that rp_filter participates in the firewall rebuild rollback boundary."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/firewall_ex.c"
source = SOURCE.read_text()


def body(signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    pos = opening
    while pos < len(source):
        char = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                pos += 2
                continue
            if char == "/" and nxt == "/":
                state = "line"
                pos += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:pos]
        elif state == "quote":
            if char == chr(92):
                pos += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            pos += 2
            continue
        pos += 1
    raise AssertionError("unterminated C function: " + signature)


startup = body("start_firewall_ex_locked(void)")
reader = body("firewall_rp_filter_read_current(")
restorer = body("firewall_rp_filter_restore_if_current(")

assert "firewall_rp_filter_parse_value(buffer, value)" in reader
assert '"/proc/sys/net/ipv4/conf/%s/rp_filter"' in reader
assert "rc_io_open_with_retry(path, O_RDONLY, rc_io_system_open, NULL)" in reader
retry_policy = Path("trunk/user/rc/src/rc_io_retry_policy.h").read_text()
retry_test = Path("trunk/user/rc/src/tests/rc_io_retry_policy.c").read_text()
vpn_lease = body("include_vpns_clients(FILE *fp, int *lease_lock_fd)")
assert ("rc_io_open_with_retry(VPN_SERVER_LEASE_FILE, O_RDONLY | O_NOFOLLOW, "
        "rc_io_system_open, NULL)") in vpn_lease
assert "rc_io_open_with_retry" in retry_policy
assert "RC_IO_MAX_EINTR_RETRIES" in retry_policy
assert "test_open_retries_transient_eintr" in retry_test
assert "test_open_retries_eintr_without_dropping_security_flags" in retry_test
assert "test_open_eintr_retry_budget_is_bounded" in retry_test
assert "test_open_does_not_retry_non_eintr_errors" in retry_test
assert "firewall_rp_filter_read_current(man_if, &rp_filter_previous)" in startup
presence = body("firewall_rp_filter_interface_is_present(")
assert "get_interface_index(ifname)" in presence
assert "firewall_rp_filter_interface_presence_status(" in presence
assert "errno = 0;" in presence
presence_policy = Path("trunk/user/rc/src/firewall_rp_filter_policy.h").read_text()
presence_test = Path("trunk/user/rc/src/tests/firewall_rp_filter_policy.c").read_text()
assert "probe_status > 0" in presence_policy
assert "if (probe_status == 0)" in presence_policy
assert "probe_errno == ENODEV || probe_errno == ENXIO" in presence_policy
assert "return probe_errno > 0 ? probe_errno : EIO;" in presence_policy
assert "test_interface_presence_distinguishes_absence_from_probe_failure();" in presence_test
presence_probe = startup.index("firewall_rp_filter_interface_is_present(")
presence_read = startup.index("firewall_rp_filter_read_current(man_if, &rp_filter_previous)")
assert presence_probe < presence_read
assert "is_interface_exist(man_if)" not in startup
assert startup.index("firewall_rp_filter_read_current(man_if, &rp_filter_previous)") < startup.index(
    'set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)'
)
assert startup.index('set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)') < startup.index(
    "firewall_core_restore_transaction_active = 1"
)
startup_compact = "".join(startup.split())
assert ("firewall_rp_filter_restore_if_current(man_if,i_rp,"
        "rp_filter_previous)") in startup_compact
assert "rp_filter_operation_failed = 1;" in startup
assert "rp_filter_rollback_failed = firewall_restore_transaction_rollback_failed(" in startup
assert "firewall_rp_filter_should_restore_snapshot(" in startup
assert "firewall_rp_filter_restore_decision(" in restorer
assert "if (status != 1)" in restorer
assert "firewall_rp_filter_write_status(1, previous_value" in restorer

policy = (ROOT / "trunk/user/rc/src/firewall_rp_filter_policy.h").read_text()
tests = (ROOT / "trunk/user/rc/src/tests/firewall_rp_filter_policy.c").read_text()
workflow = (ROOT / ".github/workflows/firewall-startup-stability.yml").read_text()
assert "firewall_rp_filter_parse_value" in policy
assert "firewall_rp_filter_should_restore_snapshot" in policy
assert "firewall_rp_filter_restore_decision" in policy
assert "firewall_rp_filter_recovery_requires_forwarding_disable" in policy
assert "test_unresolved_rp_filter_restore_fails_closed" in tests
assert "rp_filter_restore_failed = 1;" in startup
assert "if (rp_filter_rollback_failed || rp_filter_restore_failed)" in startup
assert "firewall_disable_forwarding(\"IPv4 rp_filter recovery\")" in startup
assert "another writer changed the value" in startup
assert "test_sysctl_snapshot_parser_accepts_only_complete_kernel_values" in tests
assert "test_snapshot_restore_requires_a_successful_firewall_rollback" in tests
assert "test_restore_decision_does_not_overwrite_a_newer_writer" in tests
for trigger in ('"scripts/check_firewall_rp_filter_transaction.py"',):
    assert workflow.split("  pull_request:", 1)[0].count(trigger) == 1
    assert workflow.split("  pull_request:", 1)[1].split("jobs:", 1)[0].count(trigger) == 1
assert "Verify rp_filter rolls back with a failed firewall rebuild" in workflow
print("Firewall rp_filter snapshot/rollback transaction: PASS")
