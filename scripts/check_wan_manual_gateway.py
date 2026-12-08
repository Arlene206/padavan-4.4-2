#!/usr/bin/env python3
"""Require checked unicast validation before static MAN gateway routes."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
IPV4_POLICY = (ROOT / "trunk/user/rc/src/wan_ipv4_endpoint_policy.h").read_text()


def function_body(text: str, signature: str) -> str:
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    gateway = function_body(
        SOURCE,
        "add_man_gateway_routes(char *man_ifname, int unit, int metric, int *gateway_route_status)",
    )
    compact = "".join(gateway.split())
    snapshot = compact.index("wan_man_gateway_snapshot(")
    optional_gate = compact.index("if(!is_valid_ipv4(man_gate))return0;", snapshot)
    unicast_gate = compact.index(
        "if(!wan_ipv4_literal_is_usable_unicast(man_gate))", optional_gate
    )
    status_merge = compact.index(
        "status=route_status_accumulate(status,EINVAL);", unicast_gate
    )
    output_merge = compact.index(
        "*gateway_route_status=route_status_accumulate(*gateway_route_status,EINVAL);",
        status_merge,
    )
    errno_gate = compact.index("errno=EINVAL;", output_merge)
    failure_return = compact.index("returnstatus;", errno_gate)
    first_route = compact.index("route_add(man_ifname,metric,", failure_return)
    assert snapshot < optional_gate < unicast_gate < status_merge
    assert status_merge < output_merge < errno_gate < failure_return < first_route
    assert "first_octet!=127U" in "".join(IPV4_POLICY.split())
    assert "first_octet<224U" in "".join(IPV4_POLICY.split())
    assert "inet_pton(AF_INET,text,&address)==1" in "".join(IPV4_POLICY.split())
    assert "refusing non-unicast or non-literal MAN gateway" in gateway
    viptv_policy = (ROOT / "trunk/user/rc/src/wan_viptv_static_policy.h").read_text()
    viptv_test = (ROOT / "trunk/user/rc/src/tests/wan_viptv_static_policy.c").read_text()
    require_static = (
        "wan_viptv_static_address_is_valid(viptv_addr_setting," in SOURCE and
        "wan_viptv_static_gateway_is_valid_or_empty(viptv_gate_setting)" in SOURCE and
        "wan_viptv_static_gateway_is_present(viptv_gate)" in SOURCE and
        "wan_viptv_static_gateway_is_present(context->gateway)" in SOURCE and
        "wan_viptv_static_address_is_valid(context->ipaddr, context->netmask)" in SOURCE and
        "wan_viptv_static_gateway_is_present(context->gateway)" in SOURCE
    )
    assert require_static, "static IPTV must validate address/netmask and optional gateway before publication and route add"
    assert '#include "wan_ipv4_endpoint_policy.h"' in viptv_policy
    assert "wan_ipv4_literal_is_usable_unicast(address)" in viptv_policy
    assert "wan_ipv4_literal_is_usable_unicast(gateway)" in viptv_policy
    assert 'strcmp(gateway, "0.0.0.0") == 0' in viptv_policy
    for case in (
        'wan_viptv_static_address_is_valid("192.168.1", "255.255.255.0")',
        'wan_viptv_static_address_is_valid("127.0.0.1", "255.255.255.0")',
        'wan_viptv_static_gateway_is_valid_or_empty("127.1")',
        'wan_viptv_static_gateway_is_valid_or_empty("0x7f000001")',
        'wan_viptv_static_gateway_is_valid_or_empty("0.0.0.0")',
    ):
        assert case in viptv_test, "static IPTV IPv4 regression missing: " + case
    print("Static MAN and IPTV gateways reject non-unicast and legacy aliases before route creation: PASS")


if __name__ == "__main__":
    main()
