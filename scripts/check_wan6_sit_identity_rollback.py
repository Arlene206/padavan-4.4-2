#!/usr/bin/env python3
"""Guard atomic SIT tunnel, identity and derived LAN address publication."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/wan6_identity_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/rc/src/tests/wan6_identity_policy.c").read_text(encoding="utf-8")
IPV4_POLICY = (ROOT / "trunk/user/rc/src/wan_ipv4_endpoint_policy.h").read_text(encoding="utf-8")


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
            if char == "\n":
                state = "code"
        elif state == "block-comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "string":
            if char == "\\":
                index += 1
            elif char == '"':
                state = "code"
        elif state == "character":
            if char == "\\":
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


def verify_function_body_scanner() -> None:
    fixture = r'''int sample(void) {
    const char *message = "brace } and escaped \" quote";
    char quote = '\'';
    // ignored closing brace }
    /* ignored opening brace { */
    if (1) {
        return 0;
    }
}
int after(void) { return 1; }
'''
    body = function_body(fixture, "int sample(void)")
    assert "return 0;" in body
    assert "int after" not in body


def main() -> None:
    verify_function_body_scanner()
    identity_callback = "wan6_identity_set_value(void *context, int unit,"
    callback_declarations = [
        match.start() for match in re.finditer(re.escape(identity_callback), SOURCE)
    ]
    sit_start = SOURCE.index("start_sit_tunnel_with_snapshot(")
    assert len(callback_declarations) == 2
    assert callback_declarations[0] < sit_start < callback_declarations[1], (
        "SIT startup must see a prototype for its NVRAM identity callback before use"
    )
    sit = function_body(SOURCE, "start_sit_tunnel_with_snapshot(")
    wan_up = function_body(SOURCE, "int wan6_up(")
    assert "identity_publish_attempted = 1;" in sit
    sit_compact = "".join(sit.split())
    assert "wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_normalized,sizeof(wan_gate4_normalized),&wan_gate4_has_gateway)" in sit_compact
    assert "route_gateway=wan_gate4_has_gateway?wan_gate4_normalized:NULL;" in sit_compact
    gateway_normalize = sit_compact.index(
        "wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_normalized,"
    )
    endpoint_route_add = sit_compact.index("route_add(wan_ifname,0,sit_ep,")
    assert gateway_normalize < endpoint_route_add, (
        "strict IPv4 gateway normalization must precede the legacy inet_aton-backed route helper"
    )
    assert sit_compact.count(
        "wan6_sit_route4_publish(unit,wan_ifname,sit_ep,route_gateway)"
    ) == 2, "both route ownership writes must persist the normalized gateway"
    assert "test_sit_route4_gateway_normalization_is_strict_and_preserves_optional_default" in TEST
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
    assert "start_sit_tunnel_with_snapshot(" in wan_up
    sit_recovery = function_body(
        POLICY, "wan6_sit_identity_retain_after_cleanup_failure("
    )
    assert "if (cleanup_status == 0" in sit_recovery
    assert "previous_identity_is_sit && !identity_publish_attempted" in sit_recovery
    assert "wan6_identity_retain_recovery_handle(" in sit_recovery
    assert "test_sit_cleanup_failure_publishes_recovery_identity_before_first_commit" in TEST
    assert "test_sit_cleanup_failure_keeps_existing_identity_without_rewrite" in TEST
    assert "test_sit_cleanup_failure_repairs_identity_after_partial_publication" in TEST
    sit_cleanup = sit[sit.index("if (tunnel_cleanup_required)"):]
    assert "if (cleanup_status != 0)" in sit_cleanup
    assert "wan6_sit_identity_retain_after_cleanup_failure(" in sit_cleanup
    assert "previous_identity_is_sit, identity_publish_attempted," in sit_cleanup
    assert "failed to publish SIT recovery interface identity" in sit_cleanup
    assert "wan6_sit_identity_cleanup_should_clear(" in POLICY
    assert "test_sit_identity_cleanup_decision" in TEST
    assert "wan_ipv4_address_is_usable_unicast" in IPV4_POLICY
    assert "wan_ipv4_address_is_usable_unicast(&addr)" in SOURCE
    assert "wan_ipv4_address_is_usable_unicast(&address)" in POLICY
    assert "test_ipv4_endpoint_policy_rejects_nonunicast_classes" in TEST
    assert "test_sit_route4_record_rejects_nonunicast_ipv4_fields" in TEST
    assert 'strcmp(gateway, "0.0.0.0") == 0' in POLICY
    assert "wan6_sit_lan_addr6_publish_fn" in POLICY
    assert "publish_address(context, previous_address)" in POLICY
    assert "fake_sit_lan_addr6_publish" in TEST
    assert "test_sit_lan_addr6_publish_failure_is_reported" in TEST
    test_definitions = re.findall(r"(?m)^static void\s+(test_[A-Za-z0-9_]+)\s*\(", TEST)
    test_main = function_body(TEST, "int\nmain(void)")
    test_invocations = re.findall(
        r"(?m)^\s*(test_[A-Za-z0-9_]+)\s*\(\s*\)\s*;",
        test_main,
    )
    assert test_definitions, "SIT identity regression file must define test cases"
    assert len(test_definitions) == len(set(test_definitions)), (
        "SIT identity regression contains duplicate test definitions"
    )
    assert len(test_invocations) == len(set(test_invocations)), (
        "SIT identity main() invokes a test more than once"
    )
    assert set(test_invocations) == set(test_definitions), (
        "SIT identity main() must invoke every defined test exactly once"
    )
    print("WAN SIT rollback integration and unique test registration: PASS")


if __name__ == "__main__":
    main()
