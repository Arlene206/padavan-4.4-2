#!/usr/bin/env python3
"""Require usable-unicast DHCP gateways before lease or route side effects."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
POLICY = (SRC / "dhcp_lease_policy.h").read_text()
TEST = (SRC / "tests/dhcp_lease_policy.c").read_text()
LAN = (SRC / "net_lan.c").read_text()
WAN = (SRC / "net_wan.c").read_text()
NET = (SRC / "net.c").read_text()
ENDPOINT = (SRC / "wan_ipv4_endpoint_policy.h").read_text()
ROUTE_TRANSITION_POLICY = (SRC / "dhcp_wan_route_transition_policy.h").read_text()
ROUTE_TRANSITION_TEST = (SRC / "tests/dhcp_wan_route_transition_policy.c").read_text()
WAN_INTERFACE_POLICY = (SRC / "dhcp_wan_interface_policy.h").read_text()
WAN_INTERFACE_TEST = (SRC / "tests/dhcp_wan_interface_policy.c").read_text()
DHCP_CLIENT = (ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


def compact(source: str) -> str:
    return "".join(source.split())


def main() -> None:
    assert '#include "wan_ipv4_endpoint_policy.h"' in POLICY
    assert "returnwan_ipv4_literal_is_usable_unicast(value);" in compact(POLICY)
    assert "first_octet!=127U" in compact(ENDPOINT)
    assert "first_octet<224U" in compact(ENDPOINT)

    router = compact(body(POLICY, "dhcp_lease_router_option_parse("))
    assert "dhcp_lease_ipv4_gateway_list_is_valid(router_option,255,16,1)" in router
    changed = compact(body(POLICY, "dhcp_lease_router_is_changed("))
    assert "dhcp_lease_ipv4_gateway_list_is_valid(router_option,255,16,1)" in changed
    legacy = compact(body(POLICY, "dhcp_lease_legacy_route_list_is_valid("))
    assert "!dhcp_lease_ipv4_is_valid(token)" in legacy
    assert "!dhcp_lease_ipv4_gateway_is_valid(separator)" in legacy
    classless = compact(body(POLICY, "dhcp_lease_classless_route_list_is_valid("))
    assert "dhcp_lease_route_destination_is_valid(destination_prefix,bits)" in classless
    assert "dhcp_lease_classless_route_next_hop_is_valid(gateway,bits)" in classless
    next_hop = compact(body(POLICY, "dhcp_lease_classless_route_next_hop_is_valid("))
    assert 'strcmp(gateway,"0.0.0.0")==0' in next_hop
    assert "prefix_length<=32U" in next_hop
    normalizer = compact(body(POLICY, "dhcp_lease_route_destination_normalize("))
    assert "network.s_addr=htonl(ntohl(network.s_addr)&mask);" in normalizer
    assert "DHCP_LEASE_ROUTE_TEXT_MAX 2048U" in POLICY
    assert "length>DHCP_LEASE_ROUTE_TEXT_MAX" in compact(POLICY)
    assert "inet_ntop(AF_INET,&network,destination,destination_size)" in normalizer

    transaction = compact(body(POLICY, "static inline int\ndhcp_lease_bound_apply("))
    preflight = transaction.index(
        'if(new_gateway[0]&&strcmp(new_gateway,"0.0.0.0")!=0&&!dhcp_lease_ipv4_gateway_is_valid(new_gateway))'
    )
    delete_old = transaction.index("status=ops->delete_route(context,old_gateway)")
    add_new = transaction.index("status=ops->add_route(context,new_gateway)")
    assert preflight < delete_old < add_new
    legacy_cleanup = compact(body(
        POLICY, "dhcp_lease_legacy_gateway_is_valid_for_cleanup("
    ))
    assert "inet_aton(gateway,&address)!=0" in legacy_cleanup
    assert "address.s_addr!=INADDR_ANY" in legacy_cleanup
    assert "dhcp_lease_legacy_gateway_is_valid_for_cleanup(old_gateway)" in transaction
    assert "dhcp_lease_ipv4_gateway_is_valid(new_gateway)" in transaction
    assert "test_dhcp_legacy_gateway_cleanup_preserves_compatibility" in TEST
    assert "test_dhcp_bound_apply_cleans_legacy_gateway_alias" in TEST

    lan_dhcp_start = body(LAN, "start_udhcpc_lan(char *lan_ifname)")
    assert '"-O121"' in lan_dhcp_start
    assert '"-O249"' in lan_dhcp_start
    lan_bound = compact(body(LAN, "udhcpc_lan_bound(char *lan_ifname, int is_renew)"))
    assert "dhcp_lease_gateway_option_select(" in lan_bound
    assert "dhcp_lease_router_option_parse(" not in lan_bound
    assert 'value=getenv("staticroutes");' in lan_bound
    assert 'value=getenv("msstaticroutes");' in lan_bound
    assert "dhcp_lease_effective_ms_route_list(" in lan_bound
    assert "dhcp_lease_effective_legacy_route_list(has_routes_rfc||has_routes_ms," in lan_bound
    assert "if(!has_routes_rfc&&!has_routes_ms&&" in lan_bound
    assert lan_bound.index('value=getenv("staticroutes");') < lan_bound.index('value=getenv("msstaticroutes");') < lan_bound.index('value=getenv("routes");')
    assert "has_routes_rfc=value!=NULL;" in lan_bound
    assert "has_routes_ms=!has_routes_rfc&&value!=NULL;" in lan_bound
    assert "has_routes_rfc?lease_routes_rfc:NULL" in lan_bound
    assert "has_routes_ms?lease_routes_ms:NULL" in lan_bound
    assert lan_bound.index("dhcp_lease_gateway_option_select(") < lan_bound.index("dhcp_lease_bound_apply(")
    # A static MAN endpoint is a subnet host tuple, not just a unicast
    # literal. Reject its network/broadcast addresses before ifconfig or
    # route publication while preserving /31 and /32 host semantics.
    man_tuple = compact(body(
        WAN_INTERFACE_POLICY, "dhcp_wan_manual_endpoint_tuple_is_valid("
    ))
    assert "dhcp_lease_ipv4_host_is_valid(address,netmask)" in man_tuple
    assert "dhcp_wan_manual_endpoint_tuple_is_valid" in WAN
    man_launch = compact(body(
        WAN, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip)"
    ))
    assert (
        man_launch.index("if(!dhcp_wan_manual_endpoint_tuple_is_valid(man_addr,man_mask))")
        < man_launch.index("address_status=ifconfig(man_ifname,IFUP,man_addr,man_mask);")
    )
    man_routes = compact(body(WAN, "add_man_gateway_routes("))
    assert (
        "man_address_valid=dhcp_wan_manual_endpoint_tuple_is_valid(man_addr,man_mask);"
        in man_routes
    )
    assert '"192.0.2.0"' in WAN_INTERFACE_TEST
    assert '"192.0.2.255"' in WAN_INTERFACE_TEST
    assert "test_wan_manual_endpoint_tuple_requires_subnet_host();" in WAN_INTERFACE_TEST

    # MAN host/DNS gateway route operations must not trust merely
    # syntactically valid but non-unicast static address snapshots.
    assert "man_address_valid=dhcp_wan_manual_endpoint_tuple_is_valid(man_addr,man_mask);" in compact(WAN)
    legacy_literal = compact(body(ENDPOINT, "wan_ipv4_legacy_literal_is_usable_unicast("))
    assert "inet_aton(text,&address)!=0" in legacy_literal
    assert "wan_ipv4_address_is_usable_unicast(&address)" in legacy_literal
    legacy_snapshot = compact(body(ENDPOINT, "wan_ipv4_legacy_gateway_snapshot_cleanup_status("))
    assert 'strcmp(text,"0.0.0.0")==0' in legacy_snapshot
    assert "wan_ipv4_legacy_literal_is_usable_unicast(text)?0:EINVAL" in legacy_snapshot
    old_gateway = compact(body(ROUTE_TRANSITION_POLICY, "dhcp_wan_route_transition_old_gateway_is_valid("))
    assert "wan_ipv4_legacy_literal_is_usable_unicast(gateway)" in old_gateway
    assert '"192.0.2"' in ROUTE_TRANSITION_TEST
    assert '"0300.0000.0002.0001"' in ROUTE_TRANSITION_TEST
    assert (
        "dhcp_wan_route_transition_man_gateway_snapshot_status(man_gate,1,wan_ipv4_legacy_literal_is_usable_unicast(man_addr),dhcp_lease_netmask_is_valid(man_mask))"
        in compact(WAN)
    )
    assert (
        "if(wan_ipv4_legacy_literal_is_usable_unicast(man_addr)&&dhcp_lease_netmask_is_valid(man_mask)&&!is_same_subnet(man_gate,man_addr,man_mask))"
        in compact(WAN)
    )
    assert (
        "wan_ipv4_legacy_literal_is_usable_unicast(man_addr)&&dhcp_lease_netmask_is_valid(man_mask)&&!is_same_subnet(word,man_addr,man_mask)"
        in compact(WAN)
    )
    wan_down = compact(body(WAN, "wan_down_internal(char *wan_ifname, int unit, int is_static,"))
    assert "wan_ipv4_legacy_gateway_snapshot_cleanup_status(wan_gate)" in wan_down
    assert "wan_ipv4_legacy_literal_is_usable_unicast(wan_addr)" in wan_down
    old_address_restore = compact(body(WAN, "wan_dhcp_restore_old_address(void *opaque)"))
    assert "wan_ipv4_legacy_literal_is_usable_unicast(context->old_ip)" in old_address_restore
    old_route_restore = compact(body(WAN, "wan_dhcp_restore_old_routes(void *opaque)"))
    assert "wan_ipv4_legacy_literal_is_usable_unicast(context->old_ip)" in old_route_restore
    wan_bound = compact(body(WAN, "udhcpc_bound(char *wan_ifname, int is_renew_mode)"))
    assert "wan_ipv4_legacy_literal_is_usable_unicast(old_ip)" in wan_bound
    assert "dhcp_lease_ipv4_host_is_valid(lease_ip,lease_netmask)" in wan_bound

    wan_bound = compact(body(WAN, "udhcpc_bound(char *wan_ifname, int is_renew_mode)"))
    assert wan_bound.index("dhcp_lease_gateway_option_select(") < wan_bound.index("rc_wan_nvram_copy_snapshot(")

    wan_bound = compact(body(WAN, "udhcpc_bound(char *wan_ifname, int is_renew_mode)"))
    wan_host_validation = wan_bound.index(
        "if(!dhcp_lease_ipv4_host_is_valid(lease_ip,lease_netmask))"
    )
    assert wan_host_validation < wan_bound.index("dhcp_lease_effective_duration_seconds(")
    assert wan_host_validation < wan_bound.index("dhcp_wan_interface_apply(")
    assert wan_host_validation < wan_bound.index("wan_dhcp_interface_clear(")

    iptv_bound = compact(body(WAN, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)"))
    iptv_host_validation = iptv_bound.index(
        "if(!dhcp_lease_ipv4_host_is_valid(ip,nm))"
    )
    assert iptv_host_validation < iptv_bound.index('value=getenv("staticroutes");')
    assert iptv_host_validation < iptv_bound.index("dhcp_wan_interface_apply(")

    assert "test_dhcp_gateway_options_require_unicast_next_hops" in TEST
    assert "192.0.2.1 224.0.0.1" in TEST
    assert "test_dhcp_route_destination_normalization" in TEST
    assert "test_dhcp_classless_default_route_ownership" in TEST
    assert '"192.0.2.0/24 0.0.0.0", 128U, 1' in TEST
    assert '"0.0.0.0/0 0.0.0.0", 128U, 1' in TEST
    assert '"lanv_", 0U, "0.0.0.0"' in TEST
    assert '"192.0.2.129", 24U, destination, sizeof(destination)' in TEST
    assert '"10.20.30.129", 25U, destination, sizeof(destination)' in TEST


    # RFC 3442 requires classless option 121 before Router (3) and option 33.
    route_control = compact(body(WAN, "control_dhcp_routes("))
    assert "dhcp_lease_classless_route_is_lan_default(owner,(unsignedint)parsed_bits,gateway)" in route_control
    assert "dhcp_lease_route_destination_normalize(" in route_control
    assert "dhcp_lease_classless_route_next_hop_is_valid(gateway,(unsignedint)parsed_bits)" in route_control
    assert "dhcp_route_add_owned(owner,ifname,metric,route_destination,gateway,netmask)" in route_control
    route_manip = compact(body(NET, "route_manip("))
    # A zero next hop means a directly connected route: pin it to the interface
    # without setting RTF_GATEWAY, rather than treating it as a router address.
    assert "if(sin_addr(&rt.rt_gateway).s_addr)rt.rt_flags|=RTF_GATEWAY;" in route_manip
    assert "rt.rt_dev=ifname;" in route_manip

    request_builder = compact(body(DHCP_CLIENT, "static void add_client_options("))
    assert "#define DHCP_OPTION_CLASSLESS_STATIC_ROUTES    0x79U" in DHCP_CLIENT
    assert "#define DHCP_OPTION_MS_CLASSLESS_STATIC_ROUTES 0xf9U" in DHCP_CLIENT
    classless_121 = "packet->options[end+OPT_DATA+len]=DHCP_OPTION_CLASSLESS_STATIC_ROUTES;"
    classless_249 = "packet->options[end+OPT_DATA+len]=DHCP_OPTION_MS_CLASSLESS_STATIC_ROUTES;"
    normal_loop = "for(i=1;i<DHCP_END;i++)"
    assert classless_121 in request_builder
    assert classless_249 in request_builder
    assert request_builder.index(classless_121) < request_builder.index(classless_249) < request_builder.index(normal_loop)
    assert "i==DHCP_OPTION_CLASSLESS_STATIC_ROUTES||i==DHCP_OPTION_MS_CLASSLESS_STATIC_ROUTES" in request_builder
    print("DHCP classless-route PRL ordering (121 before Router/33): PASS")
    print("DHCP Router, RFC3442/249 and option-33 gateways require usable unicast next hops: PASS")


if __name__ == "__main__":
    main()
