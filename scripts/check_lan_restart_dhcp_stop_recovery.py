#!/usr/bin/env python3
"""Verify LAN rollback does not reconfigure a router while old AP udhcpc may run."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_lan.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/lan_restart_policy.h").read_text(encoding="utf-8")


def function_body(source, signature):
    start = source.find(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    opening = source.find("{", start)
    if opening < 0:
        raise AssertionError("missing body: " + signature)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:offset]
    raise AssertionError("unterminated body: " + signature)


def require(condition, message):
    if not condition:
        raise AssertionError(message)


stop_body = function_body(
    SOURCE, "stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)"
)
reset = stop_body.find("*interface_teardown_started = 0;")
stop = stop_body.find("stop_udhcpc_lan()")
mark = stop_body.find("*interface_teardown_started = 1;")
require(reset >= 0 and reset < stop, "teardown result is not reset before DHCP stop")
require(stop >= 0 and mark > stop, "teardown is not marked after DHCP stop")
require(
    re.search(
        r"if\s*\(\s*ap_dhcp_stop_status\s*==\s*0\s*&&\s*interface_teardown_started\s*\)\s*"
        r"\*\s*interface_teardown_started\s*=\s*1\s*;",
        stop_body,
    ) is not None,
    "teardown stage must be published only after a successful AP DHCP stop",
)
require(
    len(re.findall(r"\*\s*interface_teardown_started\s*=\s*[01]\s*;", stop_body)) == 2,
    "unexpected teardown-stage mutations",
)


stop_compact = " ".join(stop_body.split())
require(
    "conntrack_status = lan_ip_status;" in stop_compact,
    "router address snapshot failure is not retained before AP DHCP stop",
)
stop_gate = stop_compact.find("if (ap_dhcp_stop_status != 0)")
stop_return = stop_compact.find(
    "return rc_first_service_start_status(conntrack_status, ap_dhcp_stop_status);",
    stop_gate,
)
require(
    stop_gate >= 0 and stop_return > stop_gate,
    "AP DHCP stop failure must be merged with the earlier conntrack/address status",
)
require(
    "return ap_dhcp_stop_status;" not in stop_compact,
    "AP DHCP stop failure still masks an earlier LAN address snapshot failure",
)

public_stop = function_body(SOURCE, "stop_lan(int is_ap_mode)")
require(
    "stop_lan_with_teardown_state(is_ap_mode, NULL)" in public_stop,
    "public stop_lan ABI no longer delegates to the stage-aware implementation",
)

restart_body = function_body(SOURCE, "full_restart_lan(void)")
# LAN STP is a WebUI binary selector; do not accept arbitrary nonzero integers.
stp_read = restart_body.index('api_result = nvram_get_checked("lan_stp", &lan_stp_value);')
stp_parse = restart_body.index("lan_stp_status = rc_wan_nvram_read_int_status(", stp_read)
stp_validate = restart_body.index(
    "lan_stp_status = rc_bridge_init_boolean_selector_status(is_lan_stp);", stp_parse
)
stp_failure_gate = restart_body.index("if (lan_stp_status != 0)", stp_validate)
require(
    stp_read < stp_parse < stp_validate < stp_failure_gate,
    "LAN STP selector must be validated before the restart continues",
)
bridge_test = (ROOT / "trunk/user/rc/src/tests/bridge_init_policy.c").read_text(encoding="utf-8")
require(
    "test_switch_base_boolean_selectors_reject_nonbinary_values" in bridge_test,
    "missing boundary regression for the shared strict boolean selector",
)

require(
    "stop_lan_with_teardown_state(\n\t\tis_ap_mode, &lan_interface_teardown_started)" in restart_body,
    "full_restart_lan does not collect the stop_lan teardown stage",
)
require(
    re.search(
        r"if\s*\(\s*lan_restart_router_interface_restore_required\s*\("
        r"\s*is_ap_mode\s*,\s*lan_interface_teardown_started\s*\)\s*\)\s*\{"
        r"[\s\S]*?start_lan\(0,\s*1\)\s*\);\s*\}",
        restart_body,
    ) is not None,
    "router LAN interface restore is not guarded by the completed teardown stage",
)
require(
    re.search(
        r"if\s*\(dnsmasq_status\s*==\s*0\s*&&\s*"
        r"lan_restart_dnsmasq_restore_allowed\s*\("
        r"\s*is_ap_mode\s*,\s*lan_interface_teardown_started\s*\)\s*\)\s*\{"
        r"[\s\S]*?start_dns_dhcpd_locked\(is_ap_mode\)",
        restart_body,
    ) is not None,
    "DNSMasq restore is not gated by a safe target-mode LAN recovery state",
)
require("lan_restart_router_interface_restore_required" in POLICY, "missing router restore policy")
require("lan_restart_dnsmasq_restore_allowed" in POLICY, "missing DNSMasq restore policy")
require("lan_restart_abort_errno" in POLICY, "missing AP teardown errno policy")

record_status = function_body(SOURCE, "lan_restart_record_status(")
require(
    "int status_errno = errno;" in record_status and
    "int recorded_status = lan_restart_stop_errno(status, status_errno);" in record_status and
    "rc_first_service_start_status(*first_status, recorded_status)" in record_status and
    "status, recorded_status);" in record_status,
    "LAN restart status recorder must preserve a negative operation's captured errno",
)
require(
    "test_recorded_status_preserves_first_errno" in
    (ROOT / "trunk/user/rc/src/tests/lan_restart_policy.c").read_text(encoding="utf-8"),
    "missing errno-preserving LAN restart recorder regression",
)

vpn_stop = restart_body.index("vpn_status = stop_vpn_server();")
vpn_capture = restart_body.index(
    "vpn_stop_errno = lan_restart_stop_errno(vpn_status, errno);", vpn_stop
)
vpn_gate = restart_body.index("if (vpn_status != 0)", vpn_capture)
vpn_abort_end = restart_body.find("return restart_status;", vpn_gate)
require(vpn_abort_end >= 0, "VPN stop abort path does not return the accumulated status")
vpn_abort = restart_body[vpn_gate:vpn_abort_end]
require(
    restart_body.rfind("errno = 0;", 0, vpn_stop) >= 0
    and vpn_stop < vpn_capture < vpn_gate
    and "errno = restart_status > 0 ? restart_status : vpn_stop_errno;" in vpn_abort,
    "VPN stop errno must be isolated and restored on preflight abort",
)
# full_restart_lan records a deferred remote-syslog NVRAM error before WAN,
# STP, VPN and lifecycle-lock preflight. Later aborts must return that first
# error rather than replacing it with the error that happened to abort work.
for gate, status in (
    ("if (wan_err_status != 0)", "wan_err_status"),
    ("if (lan_stp_status != 0)", "lan_stp_status"),
    ("if (vpn_status != 0)", "vpn_status"),
):
    gate_offset = restart_body.index(gate)
    block = function_body(restart_body[gate_offset:], gate)
    block_compact = " ".join(block.split())
    require(
        f"rc_first_service_start_status( restart_status, {status})" in block_compact
        and "return restart_status;" in block_compact,
        f"{status} early abort does not preserve an earlier restart error",
    )
lock_failure = restart_body.split("if (dnsmasq_lock < 0)", 1)[1].split("\n\t}", 1)[0]
require(
    "rc_first_service_start_status(\n\t\t\trestart_status, dnsmasq_lock_errno)" in lock_failure
    and "restart_status = dnsmasq_lock_errno;" not in lock_failure,
    "DNSMasq lock failure can overwrite an earlier restart error",
)
for fallback in ("ancillary_stop_error", "upnp_stop_errno", "dnsmasq_abort_errno"):
    require(
        f"errno = restart_status > 0 ? restart_status : {fallback};" in restart_body,
        f"{fallback} abort does not restore the first restart errno",
    )
require(
    "test_full_restart_preserves_remote_setting_error" in
    (ROOT / "trunk/user/rc/src/tests/lan_restart_policy.c").read_text(encoding="utf-8"),
    "missing first-error regression for full_restart_lan preflight aborts",
)

abort_restore = function_body(SOURCE, "lan_ap_teardown_abort_restore(int original_status, const char *reason)")
abort_capture = abort_restore.find("original_errno = lan_restart_stop_errno(original_status, errno)")
abort_log = abort_restore.find("restoring AP LAN after aborted teardown")
restore_call = abort_restore.find("restore_status = start_lan(1, 1);")
resume_call = abort_restore.find("resume_status = notify_run_detect_internet(2);")
errno_restore = abort_restore.find("errno = failure_errno;")
require(
    abort_capture >= 0 and abort_capture < abort_log < restore_call < resume_call < errno_restore,
    "AP rollback must capture and restore the initiating errno after rollback/resume diagnostics",
)

ap_branch_start = stop_body.find("if (is_ap_mode) {", stop_body.find("stop_udhcpc_lan()"))
ap_branch = stop_body[ap_branch_start:]
dhcp_call = stop_body.find("ap_dhcp_stop_status = stop_udhcpc_lan();")
dhcp_capture = stop_body.find("ap_dhcp_stop_errno = lan_restart_stop_errno(ap_dhcp_stop_status, errno);")
detector_capture = ap_branch_start + ap_branch.find("status_errno = lan_restart_stop_errno(status, errno);")
monitor_call = ap_branch_start + ap_branch.find("monitor_resume_status = notify_run_detect_internet(2);")
monitor_capture = ap_branch_start + ap_branch.find("monitor_resume_errno = errno;", monitor_call - ap_branch_start)
final_log = ap_branch_start + ap_branch.find("refusing LAN teardown because AP DHCP/monitor preflight was incomplete")
final_restore = ap_branch_start + ap_branch.find("errno = status_errno;", final_log - ap_branch_start)
require(
    ap_branch_start >= 0 and dhcp_call >= 0 and dhcp_call < dhcp_capture <
    detector_capture < monitor_call < monitor_capture < final_log < final_restore,
    "AP DHCP/detector/monitor errors must be captured and restored around diagnostics",
)
require("gateway_errno = lan_restart_stop_errno(gateway_status, errno);" in stop_body,
        "AP gateway snapshot errno is not captured before logging")
require("pause_errno = lan_restart_stop_errno(pause_status, errno);" in stop_body,
        "AP monitor pause errno is not captured before logging")
require("conntrack_errno = lan_restart_stop_errno(lan_ip_status, errno);" in stop_body,
        "router-mode old LAN address errno is not saved before logging")
for capture, diagnostic in (
    ("conntrack_errno = lan_restart_stop_errno(conntrack_status, errno);",
     "LAN conntrack cleanup failed"),
    ("route_errno = lan_restart_stop_errno(route_status, errno);",
     "LAN route cleanup failed"),
    ("ipv6_errno = lan_restart_stop_errno(ipv6_status, errno);",
     "LAN IPv6 address cleanup failed"),
    ("bridge_errno = lan_restart_stop_errno(bridge_status, errno);",
     "ifconfig(IFNAME_BR, 0, NULL, NULL);"),
):
    require(capture in stop_body and diagnostic in stop_body,
            "router cleanup errno is not captured before diagnostics: " + diagnostic)
final_bridge = stop_body.find("bridge_status = ifconfig(IFNAME_BR, 0, NULL, NULL);")
final_restore = stop_body.find("errno = teardown_errno > 0 ? teardown_errno : EIO;")
require(final_bridge >= 0 and final_restore > final_bridge,
        "router final errno is not restored after bridge cleanup")
require(
    stop_body.find("teardown_errno = lan_restart_abort_errno(") >
    stop_body.find("bridge_errno = lan_restart_stop_errno(bridge_status, errno);"),
    "router cleanup errno aggregation must follow all cleanup operations",
)
router_gate = stop_body.find("if (ap_dhcp_stop_status != 0)")
router_capture = stop_body.find("failure_errno = lan_restart_abort_errno(", router_gate)
router_log = stop_body.find("refusing router-mode LAN teardown", router_gate)
router_restore = stop_body.find("errno = failure_errno;", router_log)
require(
    router_gate >= 0 and router_gate < router_capture < router_log < router_restore,
    "router-mode DHCP stop refusal must restore the first LAN-address/DHCP errno",
)
print("LAN restart AP-DHCP stop recovery and errno integration: PASS")
