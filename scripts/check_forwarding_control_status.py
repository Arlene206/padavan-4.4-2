#!/usr/bin/env python3
"""Ensure IPv4/IPv6 forwarding sysctl writes are never silently discarded."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC_DIR = ROOT / "trunk/user/rc/src"
NET = (RC_DIR / "net.c").read_text()
IPV4_FORWARD_POLICY = (RC_DIR / "ipv4_forward_policy.h").read_text()
RC = (RC_DIR / "rc.c").read_text()
FIREWALL = (RC_DIR / "firewall_ex.c").read_text()
HEADER = (RC_DIR / "rc.h").read_text()


def body(source, signature):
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
    raise AssertionError("unterminated C body: " + signature)


def require(condition, message):
    if not condition:
        raise SystemExit("forwarding control contract: FAIL: " + message)


setter = body(NET, "set_ipv4_forward(int is_on)")
writer = body(NET, "write_ipv4_forward_sysctl(void *context, int enabled)")
require("return rc_ipv4_forward_apply(is_on, write_ipv4_forward_sysctl, NULL);" in setter,
        "set_ipv4_forward must return the checked policy result")
require('return fput_int("/proc/sys/net/ipv4/ip_forward", enabled);' in writer,
        "writer must return actual kernel sysctl result")
require("int set_ipv4_forward(int is_on);" in HEADER,
        "rc.h must expose the result-bearing setter")
ipv4_apply = body(IPV4_FORWARD_POLICY, "rc_ipv4_forward_apply(int enabled")
require("errno = 0;" in ipv4_apply
        and "if (status == -1)" in ipv4_apply
        and "operation_errno > 0 ? operation_errno : EIO" in ipv4_apply
        and "if (status == INT_MIN)" in ipv4_apply,
        "IPv4 forwarding policy must preserve raw -1 errno and guard INT_MIN")

startup = body(RC, "if (firewall_startup_status != 0)")
ipv4_disable_call = startup.index("ipv4_forward_disable_status = set_ipv4_forward(0);")
ipv4_errno_capture = startup.index("ipv4_forward_disable_errno = errno;", ipv4_disable_call)
ipv4_normalize = startup.index(
    "ipv4_forward_disable_status = rc_service_start_status_with_errno(",
    ipv4_errno_capture,
)
ipv4_report = startup.index("ipv4_forward_disable_status);", ipv4_normalize)
require(ipv4_disable_call < ipv4_errno_capture < ipv4_normalize < ipv4_report,
        "boot must capture and normalize IPv4 forwarding errno before diagnostics")

ipv6_disable_match = re.search(
    r'ipv6_forward_disable_status\s*=\s*set_interface_conf_int\s*\(\s*"ipv6"\s*,\s*"all"\s*,\s*"forwarding"\s*,\s*0\s*\)\s*;',
    startup,
)
require(ipv6_disable_match is not None,
        "boot must capture IPv6 forwarding disable result")
ipv6_disable_call = ipv6_disable_match.start()
ipv6_errno_capture = startup.index("ipv6_forward_disable_errno = errno;", ipv6_disable_call)
ipv6_normalize = startup.index(
    "ipv6_forward_disable_status = rc_service_start_status_with_errno(",
    ipv6_errno_capture,
)
ipv6_report = startup.index("ipv6_forward_disable_status);", ipv6_normalize)
require(ipv6_disable_call < ipv6_errno_capture < ipv6_normalize < ipv6_report,
        "boot must capture and normalize IPv6 forwarding errno before diagnostics")
require("start_wan();" not in startup, "firewall rejection must never start WAN")

shutdown = body(RC, "shutdown_router(int level)")
require("forward_stop_status = set_ipv4_forward(0);" in shutdown
        and "lan_wan_stop_status, forward_stop_status);" in shutdown,
        "shutdown must include forwarding disable in persistence gate")

disable_helper = body(FIREWALL, "firewall_disable_forwarding(const char *operation)")
ipv4_rollback_call = disable_helper.index("next_status = set_ipv4_forward(0);")
ipv4_rollback_errno = disable_helper.index("next_errno = errno;", ipv4_rollback_call)
ipv4_rollback_normalize = disable_helper.index(
    "next_status = rc_service_start_status_with_errno(",
    ipv4_rollback_errno,
)
ipv6_rollback_match = re.search(
    r'next_status\s*=\s*set_interface_conf_int\s*\(\s*"ipv6"\s*,\s*"all"\s*,\s*"forwarding"\s*,\s*0\s*\)\s*;',
    disable_helper,
)
require(ipv6_rollback_match is not None,
        "rollback helper must capture IPv6 forwarding disable result")
ipv6_rollback_errno = disable_helper.index("next_errno = errno;", ipv6_rollback_match.start())
ipv6_rollback_normalize = disable_helper.index(
    "next_status = rc_service_start_status_with_errno(",
    ipv6_rollback_errno,
)
require(
    ipv4_rollback_call < ipv4_rollback_errno < ipv4_rollback_normalize
    < ipv6_rollback_match.start() < ipv6_rollback_errno < ipv6_rollback_normalize,
    "rollback helper must capture/normalize both forwarding sysctl errors before aggregation",
)
apply = body(FIREWALL, "firewall_apply_core_restore(const char *operation")
require("forward_status = firewall_disable_forwarding(" in apply
        and "result = rc_first_service_start_status(result, forward_status);" in apply,
        "standalone rollback must retain forwarding-disable failure")
firewall_start = body(FIREWALL, "start_firewall_ex_locked(void)")
require(firewall_start.count("forward_status = firewall_disable_forwarding(") == 3,
        "rp_filter preflight and both rebuild rollback branches must check forwarding disable")
require('firewall_disable_forwarding("IPv4 rp_filter recovery")' in firewall_start,
        "unresolved rp_filter write recovery must disable forwarding")
require("if (rp_filter_rollback_failed || rp_filter_restore_failed)" in firewall_start,
        "unresolved rp_filter rollback must enter the fail-closed branch")
require("forward_status = set_ipv4_forward(1);" in firewall_start
        and "status = rc_first_service_start_status(status, forward_status);" in firewall_start,
        "normal firewall setup must report failed IPv4 forwarding enable")

for label, source in (("rc.c", RC), ("firewall_ex.c", FIREWALL)):
    require(not re.findall(r"(?m)^\s*set_ipv4_forward\([^;]+\);", source),
            label + " contains ignored IPv4 forwarding call")
    require(not re.findall(
        r'(?m)^\s*set_interface_conf_int\("ipv6",\s*"all",\s*"forwarding",\s*0\);',
        source),
        label + " contains ignored IPv6 forwarding-disable call")
print("IPv4/IPv6 forwarding sysctl status propagation: PASS")
