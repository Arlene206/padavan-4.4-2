#!/usr/bin/env python3
"""Verify that manual LAN resolver publication follows successful route setup."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_lan.c").read_text()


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
    manual = function_body(SOURCE, "lan_up_manual(char *lan_ifname, char *lan_dname)")
    compact = "".join(manual.split())
    route_add = compact.index("route_status=route_add(")
    route_idempotent = compact.index(
        "route_status=route_status_idempotent_add(route_status)", route_add
    )
    route_gate = compact.index("if(route_status!=0)", route_idempotent)
    normalize = compact.index(
        "manual_lan_resolver_route_failure_errno(route_status,errno)", route_gate
    )
    unlock = compact.index("file_unlock(lock);", route_gate)
    return_route_failure = compact.index(
        "returnrc_first_service_start_status(status,route_status);", unlock
    )
    stage_resolver = compact.index("dnsmasq_file_open(resolv_temp)")
    publish_resolver = compact.index(
        "dnsmasq_file_publish(fp,resolv_temp,DNS_RESOLV_CONF,0644)"
    )
    assert route_add < route_idempotent < route_gate < normalize < unlock
    assert unlock < return_route_failure < stage_resolver < publish_resolver
    failure_path = compact[route_gate:stage_resolver]
    assert "preservingpreviousresolver" in failure_path
    assert "errno=saved_errno;" in failure_path
    assert "returnrc_first_service_start_status(status,route_status);" in failure_path
    print("Manual LAN resolver refuses publication after gateway route failure: PASS")


if __name__ == "__main__":
    main()
