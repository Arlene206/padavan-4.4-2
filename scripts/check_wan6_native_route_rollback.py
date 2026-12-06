#!/usr/bin/env python3
"""Guard native WAN IPv6 startup rollback against broad route/address flushes."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/net_wan6.c"


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start < 0:
        raise AssertionError(f"missing function: {signature}")
    opening = source.find("{", start)
    if opening < 0:
        raise AssertionError(f"missing function body: {signature}")

    depth = 0
    state = "code"
    escaped = False
    index = opening
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "line-comment":
            if char == "\n":
                state = "code"
        elif state == "block-comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state in ("string", "character"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (
                state == "character" and char == "'"
            ):
                state = "code"
        else:
            if char == "/" and next_char == "/":
                state = "line-comment"
                index += 1
            elif char == "/" and next_char == "*":
                state = "block-comment"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "character"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        index += 1
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    body = function_body(source, "int wan6_up(")
    rollback = body.split("native_failed:", 1)
    assert len(rollback) == 2, "native failure rollback label is missing"
    rollback_body = rollback[1]
    assert "int ipv6_type, allow_ra = 0, status, operation_status;" in body
    assert "allow_ra = !wan_dhcp_enabled;" in body
    assert "control_if_ipv6_autoconf(wan_ifname, allow_ra)" in body

    for route_kind in (
        "WAN6_NATIVE_ROUTE_STATIC_GATEWAY",
        "WAN6_NATIVE_ROUTE_STATIC_DEFAULT",
        "WAN6_NATIVE_ROUTE_DHCP_FALLBACK",
    ):
        assert route_kind in body, route_kind
    assert body.count("wan6_native_route_note_add(") == 3
    assert "wan6_native_route_rollback(" in rollback_body
    stop_client = rollback_body.index("operation_status = stop_dhcp6c();")
    stop_failure = rollback_body.index("if (operation_status != 0)", stop_client)
    stop_error_record = rollback_body.index(
        "rollback_status = route_status_accumulate(", stop_failure)
    ra_rollback = rollback_body.index("if (radv_touched)", stop_error_record)
    route_rollback = rollback_body.index("wan6_native_route_rollback(", ra_rollback)
    address_rollback = rollback_body.index("if (address_added)", route_rollback)
    assert stop_client < stop_failure < stop_error_record < ra_rollback < route_rollback < address_rollback
    assert "return operation_status;" not in rollback_body[stop_failure:ra_rollback]
    assert "continuing independent rollback" in rollback_body
    assert "clear_if_route6(wan_ifname)" not in rollback_body
    assert "clear_if_neigh6(wan_ifname)" not in rollback_body
    assert "clear_if_addr6(wan_ifname)" not in rollback_body
    assert 'eval("ip", "-6", "addr", "del"' in rollback_body

    delete_body = function_body(source, "wan6_native_route_delete(")
    for token in (
        '"route", "del"',
        "WAN6_NATIVE_ROUTE_STATIC_GATEWAY",
        "WAN6_NATIVE_ROUTE_STATIC_DEFAULT",
        "WAN6_NATIVE_ROUTE_DHCP_FALLBACK",
    ):
        assert token in delete_body, token

    print("WAN6 native rollback only removes routes/addresses installed by this attempt")


if __name__ == "__main__":
    main()
