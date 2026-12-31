#!/usr/bin/env python3
"""Source and workflow contract for identity-bound VPN client pppd startup."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def body(source, signature):
    match = re.search(r"(?m)^[ \\t]*" + re.escape(signature), source)
    assert match is not None, "missing function: " + signature
    start = match.start()
    opening = source.find("{", match.end())
    assert opening >= 0, "missing body: " + signature
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


vpn = read("trunk/user/rc/src/vpn_client.c")
policy = read("trunk/user/rc/src/vpn_client_pppd_start_policy.h")
test = read("trunk/user/rc/src/tests/vpn_client_pppd_start_policy.c")
client_restart_policy = read("trunk/user/rc/src/vpn_client_restart_policy.h")
restart_policy_test = read("trunk/user/rc/src/tests/vpn_server_restart_policy.c")
workflow = read(".github/workflows/vpn-server-stability.yml")
xy_workflow = read(".github/workflows/xy-c1-firmware-validation.yml")

presence = body(vpn, "vpn_client_pppd_start_identity(void *context")
assert 'process_pidfile_read_identity(pidfile, "pppd", &identity)' in presence
assert "PROCESS_PRESENCE_UNKNOWN" in presence and "errno" in presence

wait = body(vpn, "vpn_client_pppd_start_wait(unsigned int seconds")
assert "service_wait_seconds(seconds)" in wait

wait_policy = body(policy, "vpn_client_pppd_start_policy_wait_for_identity(")
assert "presence == PROCESS_PRESENCE_UNKNOWN" in wait_policy
assert "process_presence_start_retryable_unknown(" in wait_policy
assert "presence_errno" in wait_policy
assert "presence != PROCESS_PRESENCE_ABSENT" in wait_policy

start = body(vpn, "start_vpn_client_locked(void)")
ordered = (
    "i_type = config.type;",
    "firmware_update_openvpn_client_presence(\n\t\t&openvpn_owner_scan_error)",
    "vpn_client_pppd_start_identity(",
    "firmware_update_vpn_client_presence(&l2tp_scan_error)",
    "vpn_client_pppd_start_policy_combine_presence_with_openvpn(",
    "vpn_client_pppd_start_policy_prepare_route_lease(",
    "if (!config.enabled)",
    "if (i_type == 2) {",
    "process_presence_start_action_for_state(openvpn_state)",
    "PROCESS_PRESENCE_START_NOTIFY",
    "OpenVPN client is already running; leaving its credentials and configuration untouched",
    "PROCESS_PRESENCE_START_NEW",
    "vpn_client_openvpn_start_status_normalize(",
    "vpn_client_clear_runtime_state_status()",
    'eval("/usr/sbin/pppd", "file", vpnc_opt)',
    "vpn_client_pppd_start_policy_wait_for_identity_with_rollback(",
)
positions = [start.index(marker) for marker in ordered]
assert positions == sorted(positions), "all VPN protocols must reconcile PPP owners and replay stale routes before startup"
assert "VPNC_PPP_LINK_PIDFILE" in start
assert "vpn_client_pppd_start_policy_combine_presence_with_openvpn" in policy
assert "VPN client process is already running; leaving its route lease and configuration untouched" in start
assert "cannot verify VPN client process ownership; refusing startup" in start
assert "refusing VPN client startup while previous route lease cleanup is pending" in start
openvpn_start = start[start.index("if (i_type == 2) {"):]
openvpn_start_compact = " ".join(openvpn_start.split())
openvpn_launch_at = openvpn_start.index(
    "openvpn_start_status = start_openvpn_client();"
)
openvpn_errno_capture_at = openvpn_start.index(
    "openvpn_start_errno = errno;", openvpn_launch_at
)
openvpn_normalize_at = openvpn_start.index(
    "vpn_client_openvpn_start_status_normalize(", openvpn_errno_capture_at
)
openvpn_return_at = openvpn_start.index(
    "return openvpn_start_status;", openvpn_normalize_at
)
assert openvpn_launch_at < openvpn_errno_capture_at < openvpn_normalize_at < openvpn_return_at
assert "if (openvpn_start_status != 0)\n\t\t\terrno = saved_errno;" in openvpn_start
assert "return start_openvpn_client()" not in openvpn_start

assert "firmware_update_openvpn_client_presence( &openvpn_scan_error)" in openvpn_start_compact
assert "process_presence_start_action_for_state(openvpn_state)" in openvpn_start
assert "PROCESS_PRESENCE_START_NOTIFY" in openvpn_start
assert "PROCESS_PRESENCE_START_ABORT" not in openvpn_start
assert "cannot verify OpenVPN client process identity; refusing duplicate startup" in openvpn_start
openvpn_branch = openvpn_start[:openvpn_start.index("#endif")]
notify_branch = openvpn_branch[
    openvpn_branch.index("if (openvpn_action == PROCESS_PRESENCE_START_NOTIFY)") :
    openvpn_branch.index("if (openvpn_action !=")]
launch_assignment = "openvpn_start_status = start_openvpn_client();"
launch_position = openvpn_branch.index(launch_assignment)
abort_branch = openvpn_branch[
    openvpn_branch.index("if (openvpn_action !=") : launch_position]
assert "free(config.pppd_options)" in notify_branch
assert "free(config.pppd_options)" in abort_branch
assert openvpn_branch.rfind("free(config.pppd_options)", 0, launch_position) >= 0
assert "errno = 0;" in openvpn_branch[:launch_position]
assert "openvpn_start_errno = errno;" in openvpn_branch[launch_position:]
assert "vpn_client_openvpn_start_status_normalize" in client_restart_policy
assert "test_openvpn_client_legacy_start_failure_is_normalized" in restart_policy_test
assert "test_openvpn_running_identity_never_requests_a_second_launch" in test
assert "pppd did not reach confirmed running state" in start

rollback = body(vpn, "vpn_client_pppd_start_rollback(void *context")
assert 'strcmp(pidfile, VPNC_PPP_LINK_PIDFILE)' in rollback
assert "stop_vpn_client_ppp(0)" in rollback
assert "kill_services_with_pidfiles" not in rollback
grace_prototype = (
    "static int\n"
    "vpn_client_pppd_start_rollback_with_grace\n"
    "\t(void *context);"
)
start_definition = vpn.index("static int\nstart_vpn_client_locked(void)")
assert grace_prototype in vpn[:start_definition], "grace rollback callback must be declared before startup uses it"
assert vpn.index("vpn_client_pppd_start_rollback_with_grace,", start_definition) > start_definition
grace_rollback = body(vpn, "vpn_client_pppd_start_rollback_with_grace(void *context")
assert "detached_daemon_start_rollback_with_grace_ops(" in grace_rollback
assert "vpn_client_pppd_start_rollback," in grace_rollback
assert "pppd_rollback_status" in start
assert "pppd startup rollback incomplete" in start

for marker in (
    "test_transient_eagain_inventory_race_retries_until_running",
    "test_transient_eagain_inventory_race_exhausts_bounded_budget",
    "test_delayed_identity_appearance_is_accepted",
    "test_missing_identity_times_out",
    "test_unknown_identity_fails_closed_with_errno",
    "test_wait_error_and_invalid_arguments_fail_closed",
    "test_invalid_process_state_is_not_treated_as_running",
    "test_start_failure_rolls_back_once_and_preserves_original_status",
    "test_running_identity_does_not_trigger_rollback",
    "test_invalid_rollback_arguments_fail_without_invoking_cleanup",
    "test_route_lease_preflight_only_replays_for_absent_session",
    "test_route_lease_preflight_combines_all_ppp_owners",
    "test_cross_protocol_preflight_preserves_running_openvpn_owner",
    "test_openvpn_running_identity_never_requests_a_second_launch",
):
    assert marker in test, "missing pppd readiness regression: " + marker

push, pull = workflow.split("  pull_request:", 1)
tracked = (
    "trunk/user/rc/src/vpn_client.c",
    "trunk/user/rc/src/vpn_client_pppd_start_policy.h",
    "trunk/user/rc/src/tests/vpn_client_pppd_start_policy.c",
    "trunk/user/rc/src/vpn_client_restart_policy.h",
    "trunk/user/rc/src/tests/vpn_server_restart_policy.c",
    "scripts/check_vpn_client_pppd_start.py",
)
for path in tracked:
    assert push.count("      - '" + path + "'") == 1, "missing push filter: " + path
    assert pull.count("      - '" + path + "'") == 1, "missing PR filter: " + path

assert "Compile and run VPN client detached pppd identity readiness regression" in workflow
assert "scripts/check_vpn_client_pppd_start.py" in workflow
for path in (
    "trunk/user/rc/src/vpn_client_pppd_start_policy.h",
    "trunk/user/rc/src/tests/vpn_client_pppd_start_policy.c",
    "trunk/user/rc/src/vpn_client_restart_policy.h",
    "trunk/user/rc/src/tests/vpn_server_restart_policy.c",
    "scripts/check_vpn_client_pppd_start.py",
):
    assert xy_workflow.count('      - "' + path + '"') == 1, "XY-C1 must rebuild for " + path
assert '      - "trunk/user/rc/src/vpn_client.c"' in xy_workflow

print("VPN client detached pppd source and CI contract: PASS")
