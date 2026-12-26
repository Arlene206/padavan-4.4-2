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
print("LAN restart AP-DHCP stop recovery integration: PASS")
