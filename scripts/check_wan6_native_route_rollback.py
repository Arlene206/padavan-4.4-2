#!/usr/bin/env python3
import re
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
    identity = (ROOT / "trunk/user/rc/src/wan6_identity_policy.h").read_text(encoding="utf-8")
    route_policy = (ROOT / "trunk/user/rc/src/wan6_native_route_policy.h").read_text(encoding="utf-8")
    route_test = (ROOT / "trunk/user/rc/src/tests/wan6_native_route_policy.c").read_text(encoding="utf-8")
    identity_test = (ROOT / "trunk/user/rc/src/tests/wan6_identity_policy.c").read_text(encoding="utf-8")
    format_record = function_body(identity, "wan6_sit_route4_record_format(")
    parse_record = function_body(identity, "wan6_sit_route4_record_parse(")
    assert '#include "wan_ifname_policy.h"' in identity
    assert "wan_ifname_copy(validated_ifname, sizeof(validated_ifname)," in format_record
    assert "wan_ifname_copy(validated_ifname, sizeof(validated_ifname)," in parse_record
    assert "record_format_rejects_unsafe_ifname_tokens" in identity_test
    assert "record_parse_rejects_unsafe_ifname_tokens" in identity_test
    assert "cleanup_rejects_unsafe_ifname_without_mutation" in identity_test
    body = function_body(source, "int wan6_up(")
    rollback = body.split("native_failed:", 1)
    assert len(rollback) == 2, "native failure rollback label is missing"
    rollback_body = rollback[1]
    assert "int ipv6_type, allow_ra = 0, privacy_enabled = 0, status, operation_status;" in body
    assert "struct wan6_startup_snapshot startup_snapshot;" in body
    assert "wan6_read_startup_snapshot(unit, &startup_snapshot)" in body
    assert "allow_ra = startup_snapshot.allow_ra;" in body
    assert "privacy_enabled = startup_snapshot.privacy_enabled;" in body
    assert "allow_ra = !wan_dhcp_enabled;" not in body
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
    identity_retain = rollback_body.index("wan6_native_identity_retain(", stop_failure)
    stop_return = rollback_body.index("return operation_status;", identity_retain)
    ra_rollback = rollback_body.index("if (radv_touched)", stop_return)
    route_rollback = rollback_body.index("wan6_native_route_rollback(", ra_rollback)
    address_rollback = rollback_body.index("if (address_added)", route_rollback)
    assert stop_client < stop_failure < identity_retain < stop_return < ra_rollback < route_rollback < address_rollback
    assert "retaining native state" in rollback_body[stop_failure:stop_return]
    assert "failed to publish recovery interface identity" in rollback_body[identity_retain:stop_return]
    assert "return operation_status;" not in rollback_body[stop_return + 1:ra_rollback]
    assert "clear_if_route6(wan_ifname)" not in rollback_body
    assert "clear_if_neigh6(wan_ifname)" not in rollback_body
    assert "clear_if_addr6(wan_ifname)" not in rollback_body
    assert 'eval("ip", "-6", "addr", "del"' in rollback_body

    route_context_start = source.index("struct wan6_native_route_delete_context {")
    route_context_end = source.index("};", route_context_start)
    route_context = source[route_context_start:route_context_end]
    assert "char *ifname;" in route_context
    assert "char *gateway;" in route_context
    delete_body = function_body(source, "wan6_native_route_delete(")
    assert "(char *)context->" not in delete_body, (
        "route argv values must already have mutable storage; do not cast away const"
    )
    for token in (
        '"route", "del"',
        "WAN6_NATIVE_ROUTE_STATIC_GATEWAY",
        "WAN6_NATIVE_ROUTE_STATIC_DEFAULT",
        "WAN6_NATIVE_ROUTE_DHCP_FALLBACK",
    ):
        assert token in delete_body, token

    identity_reconcile = function_body(
        identity, "wan6_native_identity_reconcile_startup_failure("
    )
    assert "if (rollback_status != 0)" in identity_reconcile
    assert "wan6_identity_retain_recovery_handle(" in identity_reconcile
    assert "if (identity_publish_failed)" in identity_reconcile
    assert "wan6_clear_native_identity_after_rollback(" in identity_reconcile
    assert "test_startup_failure_publishes_identity_when_rollback_is_incomplete" in identity_test
    assert "test_startup_failure_clears_only_an_uncommitted_identity_after_full_rollback" in identity_test
    reconcile_call = rollback_body.index(
        "wan6_native_identity_reconcile_startup_failure("
    )
    assert reconcile_call > address_rollback
    assert "identity_publish_failed, rollback_status" in rollback_body[reconcile_call:reconcile_call + 300]
    assert "wan6_native_identity_reconcile_startup_failure(" in rollback_body
    assert "wan6_native_identity_retain" in source
    route_rollback_policy = function_body(
        route_policy, "wan6_native_route_rollback("
    )
    route_compact = "".join(route_rollback_policy.split())
    route_loop_call = route_compact.index("errno=0;status=delete_route(context,kind);")
    route_first_failure = route_compact.index("elseif(first_status==0){", route_loop_call)
    route_first_capture = route_compact.index(
        "first_errno=status>0?status:(errno>0?errno:EIO);",
        route_first_failure,
    )
    route_rollback_status = route_compact.index(
        "*rollback_status=first_status;", route_first_capture
    )
    route_final_restore = route_compact.index(
        "errno=first_errno>0?first_errno:EIO;", route_rollback_status
    )
    route_return = route_compact.index("returnfirst_status;", route_final_restore)
    assert (
        route_loop_call < route_first_failure < route_first_capture
        < route_rollback_status < route_final_restore < route_return
    )
    assert "int delete_errno[WAN6_NATIVE_ROUTE_COUNT];" in route_test
    assert "fake->delete_errno[kind] > 0" in route_test
    route_test_main = function_body(route_test, "int\nmain(void)")
    for regression in (
        "test_rollback_preserves_first_negative_errno_across_later_deletes",
        "test_rollback_positive_first_status_controls_errno",
        "test_rollback_last_delete_failure_preserves_its_errno",
    ):
        assert regression in route_test
        assert regression + "();" in route_test_main
    eval_helper = function_body(source, "wan6_eval_result_status(int status)")
    assert "return rc_service_eval_failure_errno(status, errno);" in eval_helper
    assert '#define WAN6_EVAL_STATUS(operation) (errno = 0, wan6_eval_result_status(operation))' in source
    assert delete_body.count("WAN6_EVAL_STATUS(eval(") == 3
    assert body.count("WAN6_EVAL_STATUS(eval(") == 5
    assert "status = WAN6_EVAL_STATUS(eval(" in body
    assert "operation_status = WAN6_EVAL_STATUS(eval(" in rollback_body
    assert '#include "service_start_status.h"' in route_test
    assert "test_eval_wait_status_is_not_an_errno" in route_test
    assert "test_eval_wait_status_is_not_an_errno();" in route_test_main

    dhcp_start_at = source.rindex("static int" + chr(10) + "start_dhcp6c_with_settings(")
    dhcp_definition = source[dhcp_start_at:]
    dhcp_start = function_body(dhcp_definition, "start_dhcp6c_with_settings(")
    dhcp_compact = "".join(dhcp_start.split())
    dhcp_launch = dhcp_compact.index(
        'errno=0;launch_status=eval("/sbin/dhcp6c","-D","LL",wan_ifname);'
    )
    dhcp_normalize = dhcp_compact.index(
        "start_errno=rc_service_eval_failure_errno(launch_status,errno);",
        dhcp_launch,
    )
    dhcp_status = dhcp_compact.index(
        "start_status=launch_status==0?0:start_errno;", dhcp_normalize
    )
    dhcp_saved_errno = dhcp_compact.index(
        "saved_errno=dhcp6c_callback_start_errno(start_status,start_errno,",
        dhcp_status,
    )
    dhcp_ownership = dhcp_compact.index(
        "dhcp6c_callback_start_requires_stop(launch_status,env_cleanup_status)",
        dhcp_saved_errno,
    )
    assert dhcp_launch < dhcp_normalize < dhcp_status < dhcp_saved_errno < dhcp_ownership
    print("WAN6 native rollback retains a teardown identity when DHCPv6 may remain active or kernel rollback is incomplete")


if __name__ == "__main__":
    main()

policy_source = (Path(__file__).resolve().parents[1] / "trunk/user/rc/src/wan6_native_route_policy.h").read_text()
assert "rc_service_start_status_errno(status, errno)" in policy_source
rollback_start = policy_source.index("wan6_native_route_rollback(")
rollback_source = policy_source[rollback_start:]
assert re.search(r"errno\s*=\s*0\s*;\s*[^;]*delete_route\s*\(", rollback_source, re.S)
