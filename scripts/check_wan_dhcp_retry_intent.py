#!/usr/bin/env python3
"""Require DHCP retry intent to be latched before WAN/IPTV network mutations."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/net_wan.c"
source = SOURCE.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"WAN DHCP retry-intent contract: FAIL: {message}")


def function_body(name: str) -> str:
    match = re.search(
        r"static\\s+int\\s+" + re.escape(name) + r"\\s*\\([^;]*?\\)\\s*\\{",
        source,
        re.S,
    )
    require(match is not None, f"missing function definition {name}")
    opening = source.find("{", match.start())
    depth = 0
    state = "code"
    index = opening
    while index < len(source):
        char = source[index]
        following = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and following == "*":
                state = "block"
                index += 1
            elif char == "/" and following == "/":
                state = "line"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening:index + 1]
        elif state == "block":
            if char == "*" and following == "/":
                state = "code"
                index += 1
        elif state == "line":
            if char == "\\n":
                state = "code"
        elif state in ("string", "char"):
            if char == "\\\\":
                index += 1
            elif (state == "string" and char == '"') or (
                state == "char" and char == "'"
            ):
                state = "code"
        index += 1
    raise SystemExit(f"WAN DHCP retry-intent contract: FAIL: unterminated {name}")


def verify_callback(name: str, interface_name: str, marker_prefix: str) -> None:
    body = function_body(name)
    preflight = re.search(
        r"publish_status\\s*=\\s*dhcp_wan_bound_retry_markers_prepare\\s*"
        r"\\((?P<args>[^;]*)\\)\\s*;\\s*"
        r"if\\s*\\(\\s*publish_status\\s*!=\\s*0\\s*\\)\\s*"
        r"\\{(?P<failure>.*?)\\n\\s*\\}",
        body,
        re.S,
    )
    require(preflight is not None, f"{name} must abort on retry-marker preflight failure")
    args = preflight.group("args")
    require("wan_dhcp_retry_marker_write" in args and marker_prefix in args,
            f"{name} uses the correct retry-marker writer/prefix")
    require("return publish_status;" in preflight.group("failure"),
            f"{name} returns the original preflight error")
    preflight_end = preflight.end()
    for operation in (
        "wan_dhcp_interface_clear",
        "dhcp_wan_interface_apply",
        "dhcp_wan_route_transition_apply",
    ):
        operation_at = body.find(operation)
        require(operation_at >= 0, f"{name} retains {operation}")
        require(preflight_end < operation_at,
                f"{name} latches retry intent before {operation}")
    require(
        body.find("dhcp_wan_bound_retry_markers_publish(") > preflight_end,
        f"{name} publishes the final lease/route/MTU result after applying the lease",
    )
    require(
        interface_name in body,
        f"{name} keeps its expected callback interface",
    )


verify_callback("udhcpc_bound", "wan_ifname", "prefix")
verify_callback("udhcpc_viptv_bound", "man_ifname", '"manv_"')
print("WAN/IPTV DHCP retry intent is latched before interface and route mutations: PASS")
