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
    print("Static MAN gateway rejects non-unicast and legacy aliases before route creation: PASS")


if __name__ == "__main__":
    main()
