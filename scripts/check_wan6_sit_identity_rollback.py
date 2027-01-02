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

    # Every fallible SIT operation clears stale errno and captures the primary
    # error before the rollback label can run cleanup or emit diagnostics.
    assert '#define WAN6_SIT_READ_CHECK(operation, description) do { \\' in SOURCE
    assert '#define WAN6_SIT_CHECK(operation, description) do { \\' in SOURCE
    assert "failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);" in SOURCE
    sit_compact = "".join(sit.split())
    failed_label = sit_compact.index("failed:")
    failure_capture = sit_compact.index(
        "if(failure_errno==0)failure_errno=status>0?status:(errno>0?errno:EIO);",
        failed_label,
    )
    rollback_start = sit_compact.index("if(lan_address_touched)", failure_capture)
    sit_final_log = sit_compact.index(
        'logmessage("WANIPv6","SITstartupfailedat%s(status=%d)",failure,status);',
        rollback_start,
    )
    sit_errno_restore = sit_compact.index(
        "errno=failure_errno>0?failure_errno:EIO;", sit_final_log
    )
    sit_return = sit_compact.index("returnstatus?status:-1;", sit_errno_restore)
    assert failed_label < failure_capture < rollback_start < sit_final_log < sit_errno_restore < sit_return

    # The two preflight branches which log and return -1 must restore their
    # positive status just like the rollback path.
    endpoint_failure = sit_compact.index("if(!snapshot||snapshot->ipv6_type!=ipv6_type||")
    endpoint_errno = sit_compact.index("failure_errno=EINVAL;", endpoint_failure)
    endpoint_log = sit_compact.index(
        'logmessage("WANIPv6","invalidIPv4endpointforSITtunnel");', endpoint_errno
    )
    endpoint_restore = sit_compact.index("errno=failure_errno;", endpoint_log)
    endpoint_return = sit_compact.index("return-1;", endpoint_restore)
    assert endpoint_failure < endpoint_errno < endpoint_log < endpoint_restore < endpoint_return

    gateway_call = sit_compact.index("status=wan6_sit_route4_gateway_normalize(")
    gateway_failure = sit_compact.index("if(status!=0){", gateway_call)
    gateway_errno = sit_compact.index(
        "failure_errno=status>0?status:(errno>0?errno:EIO);", gateway_failure
    )
    gateway_log = sit_compact.index(
        'logmessage("WANIPv6","invalidIPv4gatewayforSITendpointroute(status=%d)",status);',
        gateway_errno,
    )
    gateway_restore = sit_compact.index("errno=failure_errno;", gateway_log)
    gateway_return = sit_compact.index("return-1;", gateway_restore)
    assert gateway_call < gateway_failure < gateway_errno < gateway_log < gateway_restore < gateway_return

    # wan6_up() emits one more log after the SIT helper returns; retain errno.
    wan_up_compact = "".join(wan_up.split())
    sit_caller = wan_up_compact.index("status=start_sit_tunnel_with_snapshot(")
    sit_caller_failure = wan_up_compact.index("if(status!=0){", sit_caller)
    sit_caller_errno = wan_up_compact.index(
        "failure_errno=status>0?status:(errno>0?errno:EIO);",
        sit_caller_failure,
    )
    sit_caller_log = wan_up_compact.index(
        'logmessage("WANIPv6","SITsetupincompleteon%s(status=%d)",wan_ifname,status);',
        sit_caller_errno,
    )
    sit_caller_restore = wan_up_compact.index("errno=failure_errno;", sit_caller_log)
    sit_caller_return = wan_up_compact.index("returnstatus;", sit_caller_restore)
    assert sit_caller < sit_caller_failure < sit_caller_errno < sit_caller_log < sit_caller_restore < sit_caller_return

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
    eval_helper = function_body(SOURCE, "wan6_eval_result_status(int status)")
    assert "return rc_service_eval_failure_errno(status, errno);" in eval_helper
    assert '#define WAN6_EVAL_STATUS(operation) (errno = 0, wan6_eval_result_status(operation))' in SOURCE
    assert sit.count("WAN6_SIT_EVAL_CHECK(eval(") == 8
    assert "WAN6_SIT_CHECK(eval(" not in sit
    lan_add = function_body(SOURCE, "wan6_sit_add_lan_addr6(")
    assert "return WAN6_EVAL_STATUS(eval(" in lan_add
    assert "cleanup_status=WAN6_EVAL_STATUS(eval(" in sit_compact
    stop_sit_eval = function_body(SOURCE, "int stop_sit_tunnel(void)")
    assert "return WAN6_EVAL_STATUS(eval(" in stop_sit_eval
    wan_down = function_body(SOURCE, "static int" + chr(10) + "wan6_down_internal(")
    assert "operation_status = WAN6_EVAL_STATUS(eval(" in wan_down
    print("WAN SIT rollback integration and unique test registration: PASS")


if __name__ == "__main__":
    main()


# stop_sit_tunnel() translates a failed presence probe to -1. Preserve the
# positive probe status or the negative probe's errno across its diagnostic.
stop_sit = function_body(SOURCE, "int stop_sit_tunnel(void)")
stop_sit_compact = "".join(stop_sit.split())
stop_probe = stop_sit_compact.index(
    "errno=0;status=wan6_interface_presence_read(IFNAME_SIT,&interface_present);"
)
stop_failure = stop_sit_compact.index("if(status!=0){", stop_probe)
stop_capture = stop_sit_compact.index(
    "failure_errno=status>0?status:(errno>0?errno:EIO);", stop_failure
)
stop_log = stop_sit_compact.index(
    'logmessage("WANIPv6","cannotdetermineSITtunnelpresencebeforeremoval(status=%d)",status);',
    stop_capture,
)
stop_restore = stop_sit_compact.index("errno=failure_errno;", stop_log)
stop_return = stop_sit_compact.index("return-1;", stop_restore)
assert stop_probe < stop_failure < stop_capture < stop_log < stop_restore < stop_return


# IPv6 teardown must not combine a service selector and saved runtime
# interface read from different NVRAM generations.
teardown_policy = (ROOT / "trunk/user/rc/src/wan6_teardown_policy.h").read_text(encoding="utf-8")
teardown_test = (ROOT / "trunk/user/rc/src/tests/wan6_teardown_policy.c").read_text(encoding="utf-8")
teardown_reader = function_body(
    teardown_policy, "wan6_teardown_config_snapshot_read_with("
)
teardown_fields = teardown_reader.index('fields[0].param_name = "ip6_service"')
teardown_ifname = teardown_reader.index("fields[1].param_name = ifname_key")
teardown_transaction = teardown_reader.index("rc_wan_nvram_copy_snapshot(")
assert teardown_fields < teardown_ifname < teardown_transaction
assert "wan%d_ifname6" in teardown_reader
assert "ipv6_service_type_parse_value_status(" in teardown_reader
wan_down = function_body(
    SOURCE, "static int" + chr(10) + "wan6_down_internal("
)
wan_down_compact = "".join(wan_down.split())
stop_client = wan_down_compact.index("stop_status=stop_dhcp6c();")
callback_snapshot = wan_down_compact.index(
    "wan6_teardown_config_snapshot_read_with("
)
callback_owner_check = wan_down_compact.index(
    "wan6_teardown_callback_owner_matches("
)
teardown_snapshot_call = wan_down_compact.index(
    "wan6_teardown_config_snapshot_read_with(", stop_client
)
teardown_service = wan_down_compact.index(
    "ipv6_type=teardown_snapshot.ipv6_type", teardown_snapshot_call
)
teardown_previous_ifname = wan_down_compact.index(
    "previous_ifname=teardown_snapshot.previous_ifname", teardown_service
)
assert callback_snapshot < callback_owner_check < stop_client < teardown_snapshot_call
assert teardown_snapshot_call < teardown_service < teardown_previous_ifname
assert "get_ipv6_type_status(" not in wan_down
assert 'get_wan_unit_value_copy_status(unit,"ifname6"' not in wan_down_compact
for case in (
    "test_teardown_selector_and_runtime_ifname_share_one_generation",
    "test_teardown_snapshot_read_failure_closes_and_discards",
    "test_teardown_snapshot_close_and_begin_failures_are_visible",
):
    assert case in teardown_test and case + "();" in function_body(
        teardown_test, "int\nmain(void)"
    )

# Runtime metadata cleanup preserves the errno paired with its first nonzero
# status even though it always attempts the independent interface-name clear.
metadata_clear = function_body(POLICY, "wan6_clear_runtime_metadata(")
metadata_compact = "".join(metadata_clear.split())
metadata_dns = metadata_compact.index(
    'errno=0;operation_status=set_value(context,unit,"dns6","");'
)
metadata_dns_failure = metadata_compact.index("if(operation_status!=0){", metadata_dns)
metadata_dns_capture = metadata_compact.index(
    "first_errno=operation_status>0?operation_status:(errno>0?errno:EIO);",
    metadata_dns_failure,
)
metadata_ifname = metadata_compact.index(
    'errno=0;operation_status=set_value(context,unit,"ifname6","");',
    metadata_dns_capture,
)
metadata_ifname_first = metadata_compact.index(
    "if(status==0&&operation_status!=0){", metadata_ifname
)
metadata_ifname_capture = metadata_compact.index(
    "first_errno=operation_status>0?operation_status:(errno>0?errno:EIO);",
    metadata_ifname_first,
)
metadata_restore = metadata_compact.index(
    "errno=first_errno>0?first_errno:EIO;", metadata_ifname_capture
)
metadata_return = metadata_compact.index("returnstatus;", metadata_restore)
assert (
    metadata_dns < metadata_dns_failure < metadata_dns_capture
    < metadata_ifname < metadata_ifname_first < metadata_ifname_capture
    < metadata_restore < metadata_return
)
assert "int set_errno[4];" in TEST
assert "fake->set_errno[call] > 0" in TEST
for regression in (
    "test_metadata_clear_preserves_first_negative_errno_across_second_clear",
    "test_metadata_clear_positive_first_status_wins_over_later_failure",
    "test_metadata_clear_second_failure_errno_is_returned_when_first_succeeds",
):
    assert regression in TEST
    assert regression + "();" in function_body(TEST, "int\nmain(void)")


# Direct SIT operations which intentionally bypass WAN6_SIT_CHECK (to retain
# ownership state or translate pointer/negative returns) must capture their
# own errno before entering common rollback.
sit_direct = function_body(SOURCE, "start_sit_tunnel_with_snapshot(")
sit_direct_compact = "".join(sit_direct.split())

direct_route = sit_direct_compact.index(
    'errno=0;status=wan6_sit_endpoint_route_add_status(route_add(wan_ifname,0,sit_ep,(char*)wan6_sit_route4_gateway_argument(route_gateway),"255.255.255.255"),&wan_route_added);'
)
direct_route_failure = sit_direct_compact.index("if(status!=0){", direct_route)
direct_route_capture = sit_direct_compact.index(
    "failure_errno=status>0?status:(errno>0?errno:EIO);", direct_route_failure
)
direct_route_goto = sit_direct_compact.index("gotofailed;", direct_route_capture)
assert direct_route < direct_route_failure < direct_route_capture < direct_route_goto

direct_publish = sit_direct_compact.index(
    'errno=0;status=wan6_sit_route4_publish(unit,wan_ifname,sit_ep,route_gateway);'
)
direct_publish_failure = sit_direct_compact.index("if(status!=0){", direct_publish)
direct_publish_capture = sit_direct_compact.index(
    "failure_errno=status>0?status:(errno>0?errno:EIO);", direct_publish_failure
)
direct_publish_goto = sit_direct_compact.index("gotofailed;", direct_publish_capture)
assert direct_publish < direct_publish_failure < direct_publish_capture < direct_publish_goto

wan_ntop = sit_direct_compact.index(
    "errno=0;if(!inet_ntop(AF_INET6,&addr6,addr6s,INET6_ADDRSTRLEN)){"
)
wan_ntop_failure = sit_direct_compact.index("status=-1;", wan_ntop)
wan_ntop_capture = sit_direct_compact.index(
    "failure_errno=errno>0?errno:EIO;", wan_ntop_failure
)
wan_ntop_goto = sit_direct_compact.index("gotofailed;", wan_ntop_capture)
assert wan_ntop < wan_ntop_failure < wan_ntop_capture < wan_ntop_goto

lan_store = sit_direct_compact.index(
    "errno=0;if(store_lan_addr6(lan_addr6s)<0){"
)
lan_store_capture = sit_direct_compact.index(
    "failure_errno=errno>0?errno:EIO;", lan_store
)
lan_store_goto = sit_direct_compact.index("gotofailed;", lan_store_capture)
assert lan_store < lan_store_capture < lan_store_goto

identity_publish = sit_direct_compact.index(
    'identity_publish_attempted=1;errno=0;status=set_wan_unit_value_status(unit,"ifname6",IFNAME_SIT);'
)
identity_failure = sit_direct_compact.index("if(status!=0){", identity_publish)
identity_capture = sit_direct_compact.index(
    "failure_errno=status>0?status:(errno>0?errno:EIO);", identity_failure
)
identity_goto = sit_direct_compact.index("gotofailed;", identity_capture)
assert identity_publish < identity_failure < identity_capture < identity_goto

# All pointer-returning inet_ntop preflights clear errno and supply deterministic
# EIO only when the libc call fails without setting it.
assert sit_direct_compact.count("errno=0;if(!inet_ntop(") == 4
assert sit_direct_compact.count("if(errno==0)errno=EIO;return-1;") == 3


# LAN-address rollback retains the errno paired with its first failure while
# continuing independent kernel/NVRAM compensation callbacks.
lan_restore = function_body(POLICY, "wan6_sit_restore_lan_addr6(")
lan_restore_compact = "".join(lan_restore.split())
lan_clear = lan_restore_compact.index("errno=0;status=clear_address(context);")
lan_clear_capture = lan_restore_compact.index(
    "first_errno=status>0?status:(errno>0?errno:EIO);", lan_clear
)
lan_add = lan_restore_compact.index(
    "errno=0;status=add_address(context,previous_address);", lan_clear_capture
)
lan_add_capture = lan_restore_compact.index(
    "first_errno=status>0?status:(errno>0?errno:EIO);", lan_add
)
lan_publish = lan_restore_compact.index(
    "errno=0;status=publish_address(context,previous_address);", lan_add_capture
)
lan_publish_capture = lan_restore_compact.index(
    "first_errno=status>0?status:(errno>0?errno:EIO);", lan_publish
)
lan_errno_restore = lan_restore_compact.index(
    "errno=first_status!=0?(first_errno>0?first_errno:EIO):0;",
    lan_publish_capture,
)
lan_return = lan_restore_compact.index("returnfirst_status;", lan_errno_restore)
assert (
    lan_clear < lan_clear_capture < lan_add < lan_add_capture
    < lan_publish < lan_publish_capture < lan_errno_restore < lan_return
)
for regression in (
    "test_sit_lan_addr6_restore_preserves_first_negative_errno",
    "test_sit_lan_addr6_restore_positive_status_controls_errno",
    "test_sit_lan_addr6_restore_captures_first_later_negative_errno",
    "test_sit_lan_addr6_restore_negative_without_errno_uses_eio",
):
    assert regression in TEST
    assert regression + "();" in function_body(TEST, "int\nmain(void)")

# The SIT caller records the secondary rollback errno before logging and still
# restores the primary startup failure errno after all compensation.
sit_lan_failure = sit_direct_compact.index(
    "cleanup_status=wan6_sit_restore_lan_addr6("
)
sit_lan_if_failure = sit_direct_compact.index(
    "if(cleanup_status!=0){", sit_lan_failure
)
sit_lan_errno_capture = sit_direct_compact.index(
    "lan_rollback_errno=cleanup_status>0?cleanup_status:(errno>0?errno:EIO);",
    sit_lan_if_failure,
)
sit_lan_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtorestorepreviousLANIPv6addressafterSITstartupfailure(status=%d,errno=%d)",lan_rollback_status,lan_rollback_errno);',
    sit_lan_errno_capture,
)
sit_primary_restore = sit_direct_compact.index(
    "errno=failure_errno>0?failure_errno:EIO;", sit_lan_log
)
assert (
    sit_lan_failure < sit_lan_if_failure < sit_lan_errno_capture
    < sit_lan_log < sit_primary_restore
)


# SIT-owned IPv4 route cleanup clears stale errno before each callback and
# preserves the callback's failure errno (or a deterministic EIO) on return.
route_cleanup = function_body(POLICY, "wan6_sit_route4_cleanup_record(")
route_cleanup_compact = "".join(route_cleanup.split())
route_delete = route_cleanup_compact.index(
    "errno=0;status=delete_route(context,ifname,endpoint,gateway);"
)
route_delete_error = route_cleanup_compact.index(
    "errno=status>0?status:(errno>0?errno:EIO);", route_delete
)
route_delete_return = route_cleanup_compact.index("returnstatus;", route_delete_error)
route_clear = route_cleanup_compact.index(
    "errno=0;status=clear_record(context,unit);", route_delete_return
)
route_clear_error = route_cleanup_compact.index(
    "errno=status>0?status:(errno>0?errno:EIO);", route_clear
)
route_return = route_cleanup_compact.index("returnstatus;", route_clear_error)
assert (
    route_delete < route_delete_error < route_delete_return
    < route_clear < route_clear_error < route_return
)
for regression in (
    "test_sit_route4_cleanup_preserves_delete_errno",
    "test_sit_route4_cleanup_positive_delete_status_controls_errno",
    "test_sit_route4_cleanup_clear_errno_is_not_stale_from_delete",
):
    assert regression in TEST
    assert regression + "();" in function_body(TEST, "int\nmain(void)")

# Startup rollback must capture each secondary route/recovery-identity errno
# before attempting another callback or emitting a diagnostic.
route_direct_delete = sit_direct_compact.index(
    "errno=0;cleanup_status=route_del("
)
route_direct_capture = sit_direct_compact.index(
    "cleanup_error_errno=cleanup_status!=0?(cleanup_status>0?cleanup_status:(errno>0?errno:EIO)):0;",
    route_direct_delete,
)
route_recovery_publish = sit_direct_compact.index(
    "errno=0;record_status=wan6_sit_route4_publish(",
    route_direct_capture,
)
route_recovery_capture = sit_direct_compact.index(
    "record_error_errno=record_status!=0?(record_status>0?record_status:(errno>0?errno:EIO)):0;",
    route_recovery_publish,
)
route_recovery_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtopreserveSITendpointrouterecoveryidentity(status=%d,errno=%d)",record_status,record_error_errno);',
    route_recovery_capture,
)
route_cleanup_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtorollbackSITendpointroute(status=%d,errno=%d)",cleanup_status,cleanup_error_errno);',
    route_recovery_log,
)
assert (
    route_direct_delete < route_direct_capture < route_recovery_publish
    < route_recovery_capture < route_recovery_log < route_cleanup_log
)

sit_stop = sit_direct_compact.index("cleanup_status=stop_sit_tunnel();")
sit_stop_failure = sit_direct_compact.index("if(cleanup_status!=0){", sit_stop)
sit_stop_capture = sit_direct_compact.index(
    "cleanup_error_errno=cleanup_status>0?cleanup_status:(errno>0?errno:EIO);",
    sit_stop_failure,
)
recovery_identity = sit_direct_compact.index(
    "errno=0;identity_status=wan6_sit_identity_retain_after_cleanup_failure(",
    sit_stop_capture,
)
recovery_identity_capture = sit_direct_compact.index(
    "identity_error_errno=identity_status!=0?(identity_status>0?identity_status:(errno>0?errno:EIO)):0;",
    recovery_identity,
)
recovery_identity_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtopublishSITrecoveryinterfaceidentityaftertunnelcleanupfailure(status=%d,errno=%d)",identity_status,identity_error_errno);',
    recovery_identity_capture,
)
sit_stop_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtoremoveincompleteSITtunnel(status=%d,errno=%d)",cleanup_status,cleanup_error_errno);',
    recovery_identity_log,
)
assert (
    sit_stop < sit_stop_failure < sit_stop_capture < recovery_identity
    < recovery_identity_capture < recovery_identity_log < sit_stop_log
)


# Partial-tunnel link, route and address cleanup each preserve the callback
# errno for diagnostics without changing the original startup failure errno.
partial_link = sit_direct_compact.index(
    'errno=0;cleanup_status=WAN6_EVAL_STATUS(eval("ip","link","set","dev",IFNAME_SIT,"down"));'
)
partial_link_capture = sit_direct_compact.index(
    "cleanup_error_errno=cleanup_status!=0?(cleanup_status>0?cleanup_status:(errno>0?errno:EIO)):0;",
    partial_link,
)
partial_link_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtolowerincompleteSITtunnel(status=%d,errno=%d)",cleanup_status,cleanup_error_errno);',
    partial_link_capture,
)
partial_route = sit_direct_compact.index(
    "errno=0;cleanup_status=clear_if_route6(IFNAME_SIT);", partial_link_log
)
partial_route_capture = sit_direct_compact.index(
    "cleanup_error_errno=cleanup_status!=0?(cleanup_status>0?cleanup_status:(errno>0?errno:EIO)):0;",
    partial_route,
)
partial_route_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtoclearincompleteSITroutes(status=%d,errno=%d)",cleanup_status,cleanup_error_errno);',
    partial_route_capture,
)
partial_address = sit_direct_compact.index(
    "errno=0;cleanup_status=clear_if_addr6(IFNAME_SIT);", partial_route_log
)
partial_address_capture = sit_direct_compact.index(
    "cleanup_error_errno=cleanup_status!=0?(cleanup_status>0?cleanup_status:(errno>0?errno:EIO)):0;",
    partial_address,
)
partial_address_log = sit_direct_compact.index(
    'logmessage("WANIPv6","failedtoclearincompleteSITaddresses(status=%d,errno=%d)",cleanup_status,cleanup_error_errno);',
    partial_address_capture,
)
primary_failure_errno_restore = sit_direct_compact.index(
    "errno=failure_errno>0?failure_errno:EIO;", partial_address_log
)
assert (
    partial_link < partial_link_capture < partial_link_log
    < partial_route < partial_route_capture < partial_route_log
    < partial_address < partial_address_capture < partial_address_log
    < primary_failure_errno_restore
)


# A successful interface-presence probe must not leave stale errno attached to
# the subsequent tunnel-delete operation.
stop_delete = stop_sit_compact.index(
    'errno=0;returnWAN6_EVAL_STATUS(eval("ip","tunnel","del",IFNAME_SIT));'
)
stop_absent = stop_sit_compact.index("if(!interface_present)return0;")
assert stop_absent < stop_delete


# The route-record wrapper also separates the NVRAM read errno from all
# subsequent cleanup callbacks, including an empty-record no-op.
route_wrapper = function_body(SOURCE, "wan6_sit_route4_cleanup(")
route_wrapper_compact = "".join(route_wrapper.split())
route_read = route_wrapper_compact.index(
    'errno=0;status=get_wan_unit_value_copy_status(unit,"sit_route4",record,sizeof(record));'
)
route_read_failure = route_wrapper_compact.index("if(status!=0){", route_read)
route_read_errno = route_wrapper_compact.index(
    "errno=status>0?status:(errno>0?errno:EIO);", route_read_failure
)
route_policy_call = route_wrapper_compact.index(
    "errno=0;returnwan6_sit_route4_cleanup_record(",
    route_read_errno,
)
assert route_read < route_read_failure < route_read_errno < route_policy_call


# Successful metadata/route cleanup is also errno-clean: callback errno must
# only escape when the corresponding operation reported a failure.
metadata_success = function_body(POLICY, "wan6_clear_runtime_metadata(")
metadata_success_compact = "".join(metadata_success.split())
metadata_return = metadata_success_compact.index("returnstatus;")
assert metadata_success_compact.index("elseerrno=0;", metadata_success_compact.index("if(status!=0)")) < metadata_return
assert "test_metadata_clear_success_clears_callback_errno" in TEST
assert "test_metadata_clear_success_clears_callback_errno();" in function_body(TEST, "int\nmain(void)")

route_success_empty = route_cleanup_compact.index('if(!record[0]){errno=0;return0;}')
route_parse_error = route_cleanup_compact.index("if(status!=0){", route_success_empty)
route_parse_errno = route_cleanup_compact.index("errno=status>0?status:(errno>0?errno:EIO);", route_parse_error)
route_success_clear = route_cleanup_compact.index("elseerrno=0;returnstatus;", route_clear_error)
assert route_success_empty < route_parse_error < route_parse_errno
assert route_clear_error < route_success_clear
for regression in (
    "test_sit_route4_cleanup_success_clears_callback_errno",
    "test_sit_route4_cleanup_empty_record_is_noop",
):
    assert regression in TEST
    assert regression + "();" in function_body(TEST, "int\nmain(void)")
