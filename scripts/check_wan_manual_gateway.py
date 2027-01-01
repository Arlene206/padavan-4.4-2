#!/usr/bin/env python3
"""Require checked unicast validation before static MAN gateway routes."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
IPV4_POLICY = (ROOT / "trunk/user/rc/src/wan_ipv4_endpoint_policy.h").read_text()


def function_body(text: str, signature: str) -> str:
    # C signatures may be wrapped at arbitrary whitespace boundaries, even
    # between a function name and its opening parenthesis.
    signature_tokens = re.findall(
        r"[A-Za-z_][A-Za-z0-9_]*|[0-9]+|[^\w\s]", signature
    )
    signature_pattern = r"\s*".join(
        re.escape(token) for token in signature_tokens
    )
    match = re.search(signature_pattern, text)
    if match is None:
        raise AssertionError(f"function signature not found: {signature}")
    brace = text.index("{", match.end())
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


def require_idempotent_route_add(body: str, call: str, result: str = "route_status") -> None:
    compact = "".join(body.split())
    add_statement = f"{result}=route_add({call});"
    offset = compact.find(add_statement)
    assert offset >= 0, f"route add missing: {call}"
    tail = compact[offset + len(add_statement):]

    # Callbacks capture the raw route errno before normalizing EEXIST.
    errno_captures = (
        (
            "callback_failure_errno=rc_service_start_first_failure_errno("
            f"0,callback_failure_errno,{result},errno);"
        ),
        (
            "route_failure_errno=rc_service_start_first_negative_errno("
            f"0,route_failure_errno,{result},errno);"
        ),
    )
    for errno_capture in errno_captures:
        if tail.startswith(errno_capture):
            tail = tail[len(errno_capture):]
            break

    normalize_statement = f"{result}=route_status_idempotent_add({result});"
    assert tail.startswith(normalize_statement), (
        f"existing-route EEXIST handling missing immediately after status capture: {call}"
    )


def main() -> None:
    gateway = function_body(
        SOURCE,
        "add_man_gateway_routes(char *man_ifname, int unit, int metric, int *gateway_route_status)",
    )
    compact = "".join(gateway.split())
    snapshot = compact.index("wan_man_gateway_route_snapshot_read(unit,&snapshot)")
    route_snapshot = function_body(
        SOURCE,
        "wan_man_gateway_route_snapshot_read(int unit, struct wan_man_gateway_route_snapshot *snapshot)",
    )
    compact_route_snapshot = "".join(route_snapshot.split())
    for token in (
        "wan_nvram_transaction_begin_callback(&transaction)",
        '"wanx_gateway"',
        '"wanx_ipaddr"',
        '"wanx_netmask"',
        '"wanx_dns"',
        "proto_name,snapshot->proto_text",
        "modem_name,snapshot->modem_dev_text",
        "dns_mode_name,snapshot->dns_mode_text",
        "wan_nvram_transaction_end_callback(&transaction)",
        "wan_ipv4_startup_protocol_parse(",
        "usb_modem_wan_parse_devnum_status(",
        "rc_wan_nvram_parse_int_value(",
        "wan_teardown_man_dns_route_options_resolve(",
    ):
        assert token in compact_route_snapshot, "coherent MAN route snapshot missing: " + token
    assert compact_route_snapshot.index("wan_nvram_transaction_begin_callback(&transaction)") < compact_route_snapshot.index('"wanx_gateway"')
    assert compact_route_snapshot.index('"wanx_dns"') < compact_route_snapshot.index("proto_name,snapshot->proto_text")
    assert compact_route_snapshot.index("dns_mode_name,snapshot->dns_mode_text") < compact_route_snapshot.index("wan_nvram_transaction_end_callback(&transaction)")
    assert compact_route_snapshot.index("wan_nvram_transaction_end_callback(&transaction)") < compact_route_snapshot.index("wan_ipv4_startup_protocol_parse(")
    teardown_policy = (ROOT / "trunk/user/rc/src/wan_teardown_policy.h").read_text()
    teardown_test = (ROOT / "trunk/user/rc/src/tests/wan_teardown_policy.c").read_text()
    assert "wan_teardown_man_dns_route_options_resolve" in teardown_policy
    assert "test_man_dns_route_options_resolve_from_one_generation" in teardown_test
    assert "get_wan_unit_proto_checked_status(" not in gateway
    assert "get_usb_modem_wan_status(" not in gateway
    assert "get_wan_unit_value_int_status(" not in gateway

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

    for call in (
        'man_ifname,metric,man_gate,NULL,"255.255.255.255"',
        'man_ifname,metric,"0.0.0.0",man_gate,"0.0.0.0"',
        'man_ifname,metric,word,man_gate,"255.255.255.255"',
    ):
        require_idempotent_route_add(gateway, call)

    wan_up = function_body(
        SOURCE,
        "wan_up_internal_with_route_status(char *wan_ifname, int unit,",
    )
    for call in (
        'wan_ifname,1,wan_gate,NULL,"255.255.255.255"',
        'wan_ifname,1,"0.0.0.0",wan_gate,"0.0.0.0"',
    ):
        require_idempotent_route_add(wan_up, call)

    static_iptv_route = "".join(function_body(
        SOURCE, "wan_viptv_static_add_default_route(void *opaque)"
    ).split())
    assert (
        'returnroute_status_idempotent_add(route_add(context->ifname,10,"0.0.0.0",'
        'context->gateway,"0.0.0.0"));'
    ) in static_iptv_route

    dhcp_iptv = function_body(
        SOURCE, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)"
    )
    require_idempotent_route_add(
        dhcp_iptv,
        'man_ifname,10,"0.0.0.0",gw,"0.0.0.0"',
        "route_result",
    )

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
    viptv_launch = function_body(SOURCE, "launch_viptv_wan(void)")
    launch_compact = "".join(viptv_launch.split())
    config_snapshot = launch_compact.index("wan_viptv_config_snapshot_read(")
    snapshot_error_gate = launch_compact.index("if(ret!=0){", config_snapshot)
    snapshot_error_return = launch_compact.index("returnret;", snapshot_error_gate)
    static_mode = launch_compact.index("if(config_snapshot.mode==2)", snapshot_error_return)
    static_address_validation = launch_compact.index(
        "wan_viptv_static_address_is_valid(config_snapshot.address,config_snapshot.netmask)",
        static_mode,
    )
    static_gateway_validation = launch_compact.index(
        "wan_viptv_static_gateway_is_valid_or_empty(config_snapshot.gateway)",
        static_address_validation,
    )
    static_address_copy = launch_compact.index(
        "strcpy(viptv_addr,config_snapshot.address);", static_gateway_validation
    )
    static_mask_copy = launch_compact.index(
        "strcpy(viptv_mask,config_snapshot.netmask);", static_address_copy
    )
    static_gateway_copy = launch_compact.index(
        "strcpy(viptv_gate,config_snapshot.gateway);", static_mask_copy
    )
    vlan_probe = launch_compact.index("vlan_flags=get_interface_flags(viptv_ifname);")
    assert (
        config_snapshot < snapshot_error_gate < snapshot_error_return < static_mode <
        static_address_validation < static_gateway_validation < static_address_copy <
        static_mask_copy < static_gateway_copy < vlan_probe
    ), "static IPTV snapshot must be validated and copied before VLAN inspection or teardown"

    config_snapshot_reader = "".join(function_body(
        viptv_policy, "wan_viptv_config_snapshot_read("
    ).split())
    mode_read = config_snapshot_reader.index(
        'get_value,context,"viptv_mode",&current.mode)'
    )
    mode_range_check = config_snapshot_reader.index(
        "if(status==0&&(current.mode<0||current.mode>2))", mode_read
    )
    first_static_read = config_snapshot_reader.index(
        "if(status==0&&current.mode==2)", mode_range_check
    )
    assert mode_read < mode_range_check < first_static_read
    assert "test_viptv_config_snapshot_rejects_out_of_range_modes" in viptv_test

    configure_address = "".join(function_body(
        SOURCE, "wan_viptv_static_configure_address(void *opaque)"
    ).split())
    address_validation = configure_address.index(
        "!wan_viptv_static_address_is_valid(context->ipaddr,context->netmask)"
    )
    address_ifconfig = configure_address.index(
        "returnifconfig(context->ifname,IFUP,context->ipaddr,context->netmask);"
    )
    assert address_validation < address_ifconfig

    publish_snapshot = "".join(function_body(
        SOURCE, "wan_viptv_static_publish_snapshot(void *opaque)"
    ).split())
    publish_address_validation = publish_snapshot.index(
        "!wan_viptv_static_address_is_valid(context->ipaddr,context->netmask)"
    )
    publish_gateway_validation = publish_snapshot.index(
        "!wan_viptv_static_gateway_is_valid_or_empty(context->gateway)"
    )
    publish_call = publish_snapshot.index(
        "returnwan_dhcp_nvram_publish_values(names,values,3);"
    )
    assert publish_address_validation < publish_gateway_validation < publish_call

    add_static_route = "".join(function_body(
        SOURCE, "wan_viptv_static_add_default_route(void *opaque)"
    ).split())
    route_gateway_gate = add_static_route.index(
        "!wan_viptv_static_gateway_is_present(context->gateway)"
    )
    route_add = add_static_route.index("route_add(context->ifname,10,")
    assert route_gateway_gate < route_add

    static_start = "".join(function_body(
        viptv_policy, "wan_viptv_static_start("
    ).split())
    address_configure = static_start.index("ops->configure_address(context)")
    snapshot_publish = static_start.index("ops->publish_snapshot(context)")
    route_start = static_start.index("ops->add_default_route(context)")
    multicast_start = static_start.index("ops->start_multicast(context)")
    assert address_configure < snapshot_publish < route_start < multicast_start

    for case in (
        "test_viptv_static_tuple_and_mac_share_one_generation",
        "test_viptv_dynamic_mode_skips_unused_static_address_values",
        "test_viptv_config_snapshot_rejects_out_of_range_modes",
        "test_viptv_gateway_read_failure_closes_transaction_and_discards_snapshot",
        "test_viptv_snapshot_end_failure_discards_values",
        "test_snapshot_failure_clears_address_and_skips_routes_and_multicast",
        "test_snapshot_failure_preserves_primary_error_when_address_clear_fails",
        "test_successful_start_orders_snapshot_before_route_and_multicast",
        "test_missing_gateway_skips_default_route",
    ):
        assert case in viptv_test, "static IPTV snapshot/startup regression missing: " + case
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

    teardown_policy = (ROOT / "trunk/user/rc/src/wan_teardown_policy.h").read_text()
    teardown_test = (ROOT / "trunk/user/rc/src/tests/wan_teardown_policy.c").read_text()
    route_snapshot_reader = function_body(
        SOURCE,
        "wan_man_gateway_route_snapshot_read(int unit, struct wan_man_gateway_route_snapshot *snapshot)",
    )
    compact_snapshot = "".join(route_snapshot_reader.split())
    clear_output = compact_snapshot.index("memset(snapshot,0,sizeof(*snapshot));")
    reject_invalid_unit = compact_snapshot.index("if(unit<0)")
    read_snapshot = compact_snapshot.index(
        "wan_nvram_transaction_begin_callback(&transaction)"
    )
    invalidate_on_error = compact_snapshot.index("if(status!=0)", read_snapshot)
    invalidate_call = compact_snapshot.index(
        "wan_teardown_invalidate_man_gateway_snapshot(",
        invalidate_on_error,
    )
    return_status = compact_snapshot.index("returnstatus;", invalidate_call)
    assert clear_output < reject_invalid_unit < read_snapshot < invalidate_on_error < invalidate_call < return_status
    assert "wan_teardown_invalidate_man_gateway_snapshot(" in teardown_policy
    invalidator = "".join(function_body(
        teardown_policy, "wan_teardown_invalidate_man_gateway_snapshot("
    ).split())
    for field in ("gateway", "address", "netmask", "dns_servers"):
        assert f"if({field}){field}[0]=" in invalidator
    assert "test_failed_man_gateway_snapshot_invalidates_all_partial_fields" in teardown_test

    man_down = function_body(
        SOURCE,
        "man_down_internal(char *man_ifname, int unit, int clear_dhcp_address)",
    )
    compact_down = "".join(man_down.split())
    snapshot_failure = compact_down.index("if(snapshot_status!=0)")
    gateway_fallback = compact_down.index(
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"wanx_gateway",snapshot.gateway,sizeof(snapshot.gateway))',
        snapshot_failure,
    )
    selector_resolve = compact_down.index(
        "selector_status=wan_teardown_man_dns_route_remove_options_resolve(",
        gateway_fallback,
    )
    assert "get_wan_unit_proto_checked_status(" not in man_down
    assert "get_usb_modem_wan_status(" not in man_down
    assert 'get_wan_unit_value_int_status(unit,"dnsenable_x"' not in compact_down
    route_gateway_gate = compact_down.index(
        "if(dhcp_wan_route_transition_old_gateway_is_valid(man_gate))",
        selector_resolve,
    )
    host_route_gate = compact_down.index(
        "wan_ipv4_legacy_literal_is_usable_unicast(man_addr)&&dhcp_lease_netmask_is_valid(man_mask)&&!is_same_subnet(man_gate,man_addr,man_mask)",
        route_gateway_gate,
    )
    dns_loop = compact_down.index("foreach(word,man_dns,next)", host_route_gate)
    assert (
        "dhcp_wan_route_transition_man_gateway_snapshot_status(man_gate,1,wan_ipv4_legacy_literal_is_usable_unicast(man_addr),dhcp_lease_netmask_is_valid(man_mask))"
        in compact_down
    )
    assert snapshot_failure < gateway_fallback < selector_resolve < route_gateway_gate < host_route_gate < dns_loop
    assert "test_man_dns_route_removal_options_allow_cleanup_with_unknown_selectors" in teardown_test
    assert "cannot read MAN gateway fallback during teardown" in man_down

    multicast_stop = compact_down.index(
        "errno=0;route_status=stop_igmpproxy(man_ifname);"
    )
    multicast_errno_capture = compact_down.index(
        "first_failure_errno=rc_service_start_first_negative_errno("
        "status,first_failure_errno,route_status,errno);",
        multicast_stop,
    )
    multicast_status = compact_down.index(
        "status=route_status_accumulate(status,route_status);",
        multicast_stop,
    )
    multicast_diagnostic = compact_down.index(
        "MANmulticastteardownincomplete",
        multicast_status,
    )
    errno_restore = compact_down.index(
        "if(status<0&&first_failure_errno>0)"
        "rc_service_lifecycle_restore_errno(first_failure_errno);",
        multicast_diagnostic,
    )
    return_status = compact_down.index("returnstatus;", errno_restore)
    assert (
        multicast_stop < multicast_errno_capture < multicast_status
        < multicast_diagnostic < errno_restore < return_status
    )
    assert "test_man_down_igmp_lock_errno_survives_diagnostic" in teardown_test


    deconfig_test = "test_udhcpc_deconfig_preserves_first_negative_errno"
    deconfig = function_body(
        SOURCE,
        "udhcpc_deconfig(char *wan_ifname, int is_zcip)",
    )
    compact_deconfig = "".join(deconfig.split())
    address_clear = (
        'errno=0;interface_status=ifconfig(wan_ifname,IFUP,"0.0.0.0",NULL);'
    )
    address_capture = (
        "first_failure_errno=rc_service_start_first_negative_errno("
        "proto_status,first_failure_errno,interface_status,errno);"
    )
    address_log = 'if(interface_status!=0)logmessage('
    cleanup_call = (
        "errno=0;if(is_man)cleanup_status=man_down_internal("
        "wan_ifname,unit,reset_man_address);"
        "elsecleanup_status=wan_down_internal(wan_ifname,unit,0,0);"
    )
    cleanup_capture = (
        "first_failure_errno=rc_service_start_first_negative_errno("
        "route_status_accumulate("
        "route_status_accumulate(proto_status,interface_status),"
        "conntrack_status),first_failure_errno,cleanup_status,errno);"
    )
    final_status = (
        "callback_status=route_status_accumulate("
        "route_status_accumulate("
        "route_status_accumulate(proto_status,interface_status),"
        "conntrack_status),cleanup_status);"
    )
    errno_restore = (
        "if(callback_status<0&&first_failure_errno>0)"
        "rc_service_lifecycle_restore_errno(first_failure_errno);"
    )
    final_return = "returncallback_status;"
    for token in (
        "intfirst_failure_errno=0;",
        address_clear,
        address_capture,
        address_log,
        cleanup_call,
        cleanup_capture,
        final_status,
        errno_restore,
        final_return,
    ):
        assert token in compact_deconfig, (
            "udhcpc deconfig must preserve first raw errno: " + token
        )
    assert (
        compact_deconfig.index(address_clear)
        < compact_deconfig.index(address_capture)
        < compact_deconfig.index(address_log)
        < compact_deconfig.index(cleanup_call)
        < compact_deconfig.index(cleanup_capture)
        < compact_deconfig.index(final_status)
        < compact_deconfig.index(errno_restore)
        < compact_deconfig.index(final_return)
    )
    assert deconfig_test in teardown_test

    print("WAN/MAN/IPTV gateway and teardown errno contracts: PASS")


if __name__ == "__main__":
    main()
