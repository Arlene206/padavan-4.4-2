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
    gateway_decision = compact.index(
        "gateway_status=wan_ipv4_gateway_route_required_status(man_gate,&gateway_route_required);",
        snapshot,
    )
    invalid_gate = compact.index("if(gateway_status!=0){", gateway_decision)
    status_merge = compact.index(
        "status=route_status_accumulate(status,gateway_status);", invalid_gate
    )
    output_merge = compact.index(
        "*gateway_route_status=route_status_accumulate(*gateway_route_status,gateway_status);",
        status_merge,
    )
    errno_gate = compact.index("errno=gateway_status;", output_merge)
    failure_return = compact.index("returnstatus;", errno_gate)
    no_gateway = compact.index("if(!gateway_route_required)return0;", failure_return)
    first_route = compact.index("route_add(man_ifname,metric,", no_gateway)
    assert snapshot < gateway_decision < invalid_gate < status_merge
    assert status_merge < output_merge < errno_gate < failure_return < no_gateway < first_route
    man_up = "".join(function_body(
        SOURCE,
        "man_up_internal_with_route_status(char *man_ifname, int unit, int is_static,",
    ).split())
    classless_add = man_up.index('add_dhcp_routes_by_prefix("wanx_",man_ifname,0)')
    gateway_add = man_up.index(
        "add_man_gateway_routes(man_ifname,unit,2,gateway_route_status)"
    )
    assert classless_add < gateway_add, (
        "the classless direct /0 must be installed before the separate MAN gateway decision"
    )
    endpoint = "".join(IPV4_POLICY.split())
    assert "wan_ipv4_gateway_route_required_status" in endpoint
    decision = "".join(function_body(
        IPV4_POLICY,
        "wan_ipv4_gateway_route_required_status(",
    ).split())
    assert "wan_ipv4_gateway_snapshot_status(text)" in decision
    assert 'strcmp(text,"0.0.0.0")!=0' in decision
    assert "returnwan_ipv4_literal_is_usable_unicast(text)?0:EINVAL;" in endpoint
    assert "first_octet!=127U" in "".join(IPV4_POLICY.split())
    assert "first_octet<224U" in "".join(IPV4_POLICY.split())
    assert "inet_pton(AF_INET,text,&address)==1" in "".join(IPV4_POLICY.split())
    assert "refusing invalid MAN gateway snapshot" in gateway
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
    print("Static MAN gateways reject invalid snapshots and preserve tracked RFC3442 direct defaults: PASS")


if __name__ == "__main__":
    main()
