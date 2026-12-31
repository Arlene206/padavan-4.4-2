#!/usr/bin/env python3
"""Pin the LAN restart gate to a confirmed DNSMasq stop postcondition."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def extract_block(source, opening):
    depth = 0
    state = "code"
    pos = opening
    while pos < len(source):
        char = source[pos]
        next_char = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "/" and next_char == "*":
                state = "block_comment"
                pos += 1
            elif char == "/" and next_char == "/":
                state = "line_comment"
                pos += 1
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:pos]
        elif state in ("string", "char"):
            if char == "\\":
                pos += 1
            elif (state == "string" and char == '"') or (
                state == "char" and char == "'"
            ):
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                pos += 1
        elif state == "line_comment":
            if char == "\n":
                state = "code"
        pos += 1
    raise AssertionError("unterminated C block")


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start + len(signature))
    return extract_block(source, opening)


def assert_bridge_service_restore_gate(block):
    """Require all bridge-bound restorations to share the production readiness gate."""
    marker = "lan_restart_start_ready_bridge_services("
    assert block.count(marker) == 1
    call = block[block.index(marker):]
    for status_name in ("lltd_stop_status", "infosvr_stop_status", "networkmap_stop_status"):
        assert "rc_service_restart_after_stop(" + status_name + ")" in call
    return block.index(marker)


lan = read("trunk/user/rc/src/net_lan.c")
rc_header = read("trunk/user/rc/src/rc.h")
policy = read("trunk/user/rc/src/dnsmasq_restart_policy.h")
policy_test = read("trunk/user/rc/src/tests/dnsmasq_restart_policy.c")
workflow = read(".github/workflows/dnsmasq-lifecycle.yml")
restart = function_body(lan, "full_restart_lan(void)")

assert '#include "dnsmasq_restart_policy.h"' in lan
assert "int dnsmasq_process_status(int *scan_error);" in rc_header
assert "dnsmasq_restart_policy_stop_status" in policy


# miniupnpd's stop wrapper already confirms ABSENT or returns an error.
upnp_stop = restart.index("upnp_stop_status = stop_upnp();")
upnp_errno = restart.index(
    "upnp_stop_errno = upnp_stop_status > 0 ?", upnp_stop
)
upnp_record = restart.index(
    'lan_restart_record_status(&restart_status, "stop miniupnpd", upnp_stop_status);',
    upnp_errno,
)
upnp_gate = restart.index(
    "if (upnp_stop_status != 0)", upnp_record
)
upnp_abort = extract_block(restart, restart.index("{", upnp_gate))
dnsmasq_stop = restart.index("dnsmasq_status = stop_dns_dhcpd_locked();", upnp_gate)
assert upnp_stop < upnp_errno < upnp_record < upnp_gate < dnsmasq_stop

for forbidden in (
    "stop_dns_dhcpd_locked(",
    "stop_lan(",
    "start_lan(",
    "start_dns_dhcpd_locked(",
):
    assert forbidden not in upnp_abort, forbidden
upnp_release = upnp_abort.index("dnsmasq_lifecycle_lock_release(dnsmasq_lock)")
upnp_vpn_restore = upnp_abort.index("restart_vpn_server()")
assert upnp_release < upnp_vpn_restore
upnp_first_errno = "errno = restart_status > 0 ? restart_status : upnp_stop_errno;"
assert upnp_abort.index(upnp_first_errno) > upnp_vpn_restore
assert "rc_service_restart_after_stop(logger_stop_status)" in upnp_abort
assert "start_logger(0)" in upnp_abort
upnp_bridge_restore = assert_bridge_service_restore_gate(upnp_abort)
assert upnp_vpn_restore < upnp_bridge_restore < upnp_abort.index(upnp_first_errno)


ancillary = restart.index("ancillary_stop_error = lan_restart_ancillary_stop_error(")
logger_stop = restart.index("logger_stop_status = stop_logger()")
lltd_stop = restart.index("lltd_stop_status = stop_lltd()")
infosvr_stop = restart.index("infosvr_stop_status = stop_infosvr()")
networkmap_stop = restart.index("networkmap_stop_status = stop_networkmap()")
upnp_stop = restart.index("upnp_stop_status = stop_upnp()")
assert logger_stop < lltd_stop < infosvr_stop < networkmap_stop < ancillary < upnp_stop
for status_name, stop_call, errno_capture in (
    ("logger_stop_status", "stop_logger();", "logger_stop_errno = lan_restart_stop_errno("),
    ("lltd_stop_status", "stop_lltd();", "lltd_stop_errno = lan_restart_stop_errno("),
    ("infosvr_stop_status", "stop_infosvr();", "infosvr_stop_errno = lan_restart_stop_errno("),
    ("networkmap_stop_status", "stop_networkmap();", "networkmap_stop_errno = lan_restart_stop_errno("),
    ("upnp_stop_status", "stop_upnp();", "upnp_stop_errno = upnp_stop_status > 0 ?"),
    ("dnsmasq_status", "stop_dns_dhcpd_locked();", "dnsmasq_stop_errno = errno > 0 ? errno : EIO;"),
):
    status_pos = restart.index(status_name + " = " + stop_call)
    reset_pos = restart.rfind("errno = 0;", 0, status_pos)
    assert reset_pos >= 0, f"{status_name} must start with an isolated errno snapshot"
    assert not restart[reset_pos + len("errno = 0;"):status_pos].strip(), (
        f"{status_name} must clear stale errno immediately before its stop call"
    )
    errno_pos = restart.index(errno_capture, status_pos)
    assert status_pos < errno_pos
    if status_name in (
        "logger_stop_status", "lltd_stop_status",
        "infosvr_stop_status", "networkmap_stop_status",
    ):
        record_pos = restart.index(
            'lan_restart_record_status(&restart_status, "stop ', errno_pos
        )
        assert errno_pos < record_pos
assert '#include "lan_restart_policy.h"' in lan
policy_header = read("trunk/user/rc/src/lan_restart_policy.h")
assert "lan_restart_ancillary_stop_error" in policy_header
ancillary_gate = restart.index("if (ancillary_stop_error != 0)")
ancillary_abort = extract_block(restart, restart.index("{", ancillary_gate))
for forbidden in ("stop_upnp()", "stop_dns_dhcpd_locked()", "stop_lan(", "start_lan("):
    assert forbidden not in ancillary_abort, forbidden
ancillary_release = ancillary_abort.index("dnsmasq_lifecycle_lock_release(dnsmasq_lock)")
ancillary_vpn_restore = ancillary_abort.index("restart_vpn_server()")
assert ancillary_release < ancillary_vpn_restore
ancillary_first_errno = "errno = restart_status > 0 ? restart_status : ancillary_stop_error;"
assert ancillary_abort.index(ancillary_first_errno) > ancillary_vpn_restore
assert "rc_service_restart_after_stop(logger_stop_status)" in ancillary_abort
assert "start_logger(0)" in ancillary_abort
ancillary_bridge_restore = assert_bridge_service_restore_gate(ancillary_abort)
assert ancillary_vpn_restore < ancillary_bridge_restore < ancillary_abort.index(ancillary_first_errno)

stop = restart.index("dnsmasq_status = stop_dns_dhcpd_locked();")
errno_capture = restart.index(
    "dnsmasq_stop_errno = errno > 0 ? errno : EIO;", stop
)
stop_record = restart.index(
    'lan_restart_record_status(&restart_status, "stop DNSMasq", dnsmasq_status);',
    errno_capture,
)
presence_scan = restart.index(
    "dnsmasq_presence_status = dnsmasq_process_status(&dnsmasq_scan_error);",
    stop_record,
)
presence_switch = restart.index("switch (dnsmasq_presence_status)", presence_scan)
postcondition = restart.index(
    "dnsmasq_stop_postcondition = dnsmasq_restart_policy_stop_status(",
    presence_switch,
)
abort_gate = restart.index(
    "if (dnsmasq_stop_postcondition != 0)", postcondition
)
lan_teardown = restart.index("lan_status = stop_lan_with_teardown_state(", abort_gate)
assert stop < errno_capture < stop_record < presence_scan < presence_switch
assert presence_switch < postcondition < abort_gate < lan_teardown

gate = extract_block(restart, restart.index("{", abort_gate))
for forbidden in (
    "stop_lan(",
    "start_lan(",
    "start_dns_dhcpd_locked(",
    "phy_ports_lan_power(",
    "reset_lan_vars_status(",
    "br_set_stp(",
):
    assert forbidden not in gate, forbidden

release = gate.index("dnsmasq_lifecycle_lock_release(dnsmasq_lock)")
vpn_restore = gate.index("restart_vpn_server()")
assert release < vpn_restore
dnsmasq_first_errno = "errno = restart_status > 0 ? restart_status : dnsmasq_abort_errno;"
assert gate.index(dnsmasq_first_errno) > vpn_restore
assert "start_upnp()" not in gate
for required in (
    "PROCESS_PRESENCE_RUNNING",
    "PROCESS_PRESENCE_ABSENT",
    "PROCESS_PRESENCE_UNKNOWN",
    "case PROCESS_PRESENCE_RUNNING:",
    "case PROCESS_PRESENCE_ABSENT:",
    "case PROCESS_PRESENCE_UNKNOWN:",
):
    assert required in restart, required

for required in (
    "dnsmasq_scan_error > 0 ?",
    "dnsmasq_abort_errno = EBUSY;",
    "rc_service_restart_after_stop(logger_stop_status)",
    "start_logger(0)",
):
    assert required in gate, required
assert_bridge_service_restore_gate(gate)

for required in (
    "dnsmasq_restart_policy_stop_status(0, PROCESS_PRESENCE_ABSENT) == 0",
    "dnsmasq_restart_policy_stop_status(0, PROCESS_PRESENCE_RUNNING) == EBUSY",
    "dnsmasq_restart_policy_stop_status(0, PROCESS_PRESENCE_UNKNOWN) == EIO",
):
    assert required in policy_test, required


def occurrences(source, needle):
    result = []
    offset = 0
    while True:
        offset = source.find(needle, offset)
        if offset < 0:
            return result
        result.append(offset)
        offset += len(needle)


def assert_release_error_capture(block, label):
    release = block.index(
        "release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);"
    )
    error_gate = block.index("if (release_status != 0)", release)
    errno_capture = block.index(
        "dnsmasq_lock_errno = errno ? errno : EIO;", error_gate
    )
    diagnostic = block.index("logmessage(", error_gate)
    normalized_status = block.index(
        "release_status = dnsmasq_lock_errno;", errno_capture
    )
    recorded_status = block.index(
        "lan_restart_record_status(&restart_status", normalized_status
    )
    assert (
        release < error_gate < errno_capture < diagnostic
        < normalized_status < recorded_status
    ), f"{label}: release errno must be captured before diagnostics and recorded"


# One successful acquisition leads to exactly one release on each of the five
# mutually exclusive exits. A failed acquisition owns no descriptor to release.
acquire = "dnsmasq_lock = dnsmasq_lifecycle_lock_acquire();"
release_call = "dnsmasq_lifecycle_lock_release(dnsmasq_lock)"
acquire_positions = occurrences(restart, acquire)
release_positions = occurrences(restart, release_call)
assert len(acquire_positions) == 1
assert len(release_positions) == 5
assert restart.count(
    "release_status = dnsmasq_lifecycle_lock_release(dnsmasq_lock);"
) == 5
assert restart.index("vpn_status = stop_vpn_server();") < acquire_positions[0]
assert acquire_positions[0] < restart.index("logger_stop_status = stop_logger()")
assert acquire_positions[0] < restart.index(
    "dnsmasq_status = stop_dns_dhcpd_locked();"
)
assert restart.index(
    "dnsmasq_status = stop_dns_dhcpd_locked();"
) < restart.index(
    "dnsmasq_presence_status = dnsmasq_process_status(&dnsmasq_scan_error);"
) < release_positions[2]

lock_failure_gate = restart.index("if (dnsmasq_lock < 0)")
lock_failure = extract_block(
    restart, restart.index("{", lock_failure_gate)
)
assert "dnsmasq_lifecycle_lock_release(" not in lock_failure
assert "restart_vpn_server()" in lock_failure
assert "return restart_status;" in lock_failure

lan_abort_gate = restart.index("if (lan_status != 0)")
lan_abort = extract_block(restart, restart.index("{", lan_abort_gate))
release_blocks = (
    ("ancillary stop abort", ancillary_abort),
    ("MiniUPnP stop abort", upnp_abort),
    ("DNSMasq stop postcondition abort", gate),
    ("LAN teardown abort", lan_abort),
)
for label, block in release_blocks:
    assert block.count(release_call) == 1, label
    release_pos = block.index(release_call)
    assert block.index("restart_vpn_server()") > release_pos, label
    for helper in ("stop_dns_dhcpd_locked(", "start_dns_dhcpd_locked("):
        for helper_pos in occurrences(block, helper):
            assert helper_pos < release_pos, (
                f"{label}: {helper} called after lifecycle lock release"
            )
    assert_release_error_capture(block, label)

normal_release = release_positions[-1]
normal_release_statement = restart.rfind(
    "release_status = ", 0, normal_release
)
assert normal_release_statement >= 0
normal_tail = restart[normal_release_statement:]
for helper in ("stop_dns_dhcpd_locked(", "start_dns_dhcpd_locked("):
    assert helper not in normal_tail, (
        f"normal LAN restart calls {helper} after releasing the lifecycle lock"
    )
assert_release_error_capture(normal_tail, "normal LAN restart")

# The unlock errno is copied before logging and passed as a positive status
# into the common first-error accumulator on every release path.
for index, release_pos in enumerate(release_positions):
    record_pos = restart.index(
        "lan_restart_record_status(&restart_status", release_pos
    )
    release_block = restart[release_pos:record_pos]
    assert "if (release_status != 0)" in release_block, index
    assert "dnsmasq_lock_errno = errno ? errno : EIO;" in release_block, index
    assert "release_status = dnsmasq_lock_errno;" in release_block, index


# Keep the checker in both push and pull_request path filters.
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
script_path = '"scripts/check_lan_restart_dnsmasq_stop_gate.py"'
assert push_filters.count(script_path) == 1
assert pr_filters.count(script_path) == 1
assert (
    "Verify LAN restart aborts unless DNSMasq is confirmed absent"
    in workflow
)
print("LAN restart requires a confirmed DNSMasq stop before teardown: PASS")
