#!/usr/bin/env python3
"""Guard atomic SIT tunnel, identity and derived LAN address publication."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/wan6_identity_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/rc/src/tests/wan6_identity_policy.c").read_text(encoding="utf-8")


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 1
    index = opening + 1
    state = "code"
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "line-comment":
            if char == "\\n":
                state = "code"
        elif state == "block-comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "string":
            if char == "\\\\":
                index += 1
            elif char == '"':
                state = "code"
        elif state == "character":
            if char == "\\\\":
                index += 1
            elif char == "'":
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
    sit = function_body(SOURCE, "int start_sit_tunnel(")
    wan_up = function_body(SOURCE, "int wan6_up(")
    assert "identity_publish_attempted = 1;" in sit
    sit_compact = "".join(sit.split())
    assert 'get_wan_unit_value_copy_status(unit,"ifname6",previous_ifname6' in sit_compact
    assert "previous_identity_is_sit=strcmp(previous_ifname6,IFNAME_SIT)==0;" in sit_compact
    assert "tunnel_cleanup_required=1;" in sit_compact
    assert "wan6_sit_identity_cleanup_should_clear(previous_identity_is_sit,identity_publish_attempted)" in sit_compact
    assert 'set_wan_unit_value_status(unit, "ifname6", IFNAME_SIT)' in sit
    assert sit.index("store_lan_addr6(lan_addr6s)") < sit.index(
        'set_wan_unit_value_status(unit, "ifname6", IFNAME_SIT)'
    ) < sit.index("return 0;")
    assert "wan6_sit_restore_lan_addr6(" in sit
    assert "wan6_sit_publish_lan_addr6" in sit
    assert 'set_wan_unit_value_status(unit, "ifname6", "")' in sit
    assert sit.index("stop_sit_tunnel()") < sit.index(
        'set_wan_unit_value_status(unit, "ifname6", "")'
    )
    assert "wan6_publish_sit_identity(" not in wan_up
    assert "start_sit_tunnel(ipv6_type" in wan_up
    assert "wan6_sit_identity_cleanup_should_clear(" in POLICY
    assert "test_sit_identity_cleanup_decision" in TEST
    assert "wan6_sit_lan_addr6_publish_fn" in POLICY
    assert "publish_address(context, previous_address)" in POLICY
    assert "fake_sit_lan_addr6_publish" in TEST
    assert "test_sit_lan_addr6_publish_failure_is_reported" in TEST
    print("WAN SIT startup rolls back tunnel identity and both LAN IPv6 representations atomically")


if __name__ == "__main__":
    main()
