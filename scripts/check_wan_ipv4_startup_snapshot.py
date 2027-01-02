#!/usr/bin/env python3
"""Check that WAN startup consumes one checked NVRAM configuration tuple."""
import re
from pathlib import Path

source = Path("trunk/user/rc/src/net_wan.c").read_text()
policy = Path("trunk/user/rc/src/wan_ipv4_startup_snapshot_policy.h").read_text()
nvram_policy = Path("trunk/user/rc/src/wan_nvram_status_policy.h").read_text()
test = Path("trunk/user/rc/src/tests/wan_ipv4_startup_snapshot_policy.c").read_text()
nvram_test = Path("trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
rc_makefile = Path("trunk/user/rc/Makefile").read_text()
workflow = Path(".github/workflows/xy-c1-firmware-validation.yml").read_text()

def body(text, marker):
    start = text.index(marker)
    brace = text.index("{", start)
    depth = 0
    state = "code"
    i = brace
    while i < len(text):
        c = text[i]
        n = text[i + 1] if i + 1 < len(text) else ""
        if state == "code":
            if c == '"': state = "string"
            elif c == "'": state = "char"
            elif c == "/" and n == "*": state = "comment"; i += 1
            elif c == "/" and n == "/": state = "line"; i += 1
            elif c == "{": depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0: return text[brace + 1:i]
        elif state in ("string", "char"):
            if c == "\\": i += 1
            elif (state == "string" and c == '"') or (state == "char" and c == "'"): state = "code"
        elif state == "comment" and c == "*" and n == "/": state = "code"; i += 1
        elif state == "line" and c == "\n": state = "code"
        i += 1
    raise AssertionError(f"unterminated C function: {marker}")

start = body(source, "start_wan_internal(int *remote_service_status_out)")
assert '#include "wan_ipv4_startup_snapshot_policy.h"' in source
assert "wan_ipv4_startup_snapshot_read(0, &startup_snapshot)" in start
assert "wan_ipv4_startup_protocol_parse(" in start
assert "startup_snapshot.is_ap_mode" in start
start_compact = "".join(start.split())
snapshot_read_at = start_compact.index("wan_ipv4_startup_snapshot_read(0,&startup_snapshot)")
mode_gate_at = start_compact.index("if(startup_snapshot.is_ap_mode)")
mode_abort_at = start_compact.index(
    "returnwan_start_abort_with_remote_service_status(EAGAIN,remote_service_status_out)",
    mode_gate_at)
reset_gate_at = start_compact.index("if(wan_vars_reset_status!=0)")
security_read_at = start_compact.index('syncookies_read_result=nvram_get_checked("fw_syn_cook",&syncookies_value);')
security_parse_at = start_compact.index(
    "rc_network_sysctl_parse_syncookies_status(syncookies_read_result,syncookies_read_errno,syncookies_value,&tcp_syncookies_enabled)",
    security_read_at)
assert snapshot_read_at < mode_gate_at < mode_abort_at < reset_gate_at < security_read_at < security_parse_at
assert 'get_nvram_int_checked_status("fw_syn_cook"' not in start_compact
assert "test_ap_mode_snapshot_skips_wan_only_values" in test
assert "test_route_selector_read_failure_closes_and_clears" in test
assert "startup_snapshot.proto" in start and "startup_snapshot.ifname" in start
assert "wan_mtu = startup_snapshot.mtu;" in start
assert start.count("startup_snapshot.pppoe_manual_mode") == 2
assert "wan_auth_mode = startup_snapshot.auth_mode;" in start
assert "i_demand = startup_snapshot.pppoe_idle_time;" in start
assert "startup_snapshot.modem_devnum != 0" in start
assert "startup_snapshot.modem_type == 3" in start
assert "get_usb_modem_wan_status(unit, &is_usb_modem)" not in start
assert 'get_nvram_int_checked_status(\n\t\t\t\t"modem_type", &modem_type)' not in start
assert 'get_wan_unit_value_int_status(unit,"auth_mode"' not in "".join(start.split())
assert 'get_wan_unit_value_int_status(unit,"pppoe_idletime"' not in "".join(start.split())
assert "candidate.pppoe_idle_time" in policy and '"wan%d_pppoe_idletime"' in policy
assert "test_pppoe_idle_time_failure_invalidates_startup_tuple" in test
assert "candidate.auth_mode" in policy and '"wan%d_auth_mode"' in policy
assert "usb_modem_wan_format_nvram_key" in policy
assert "usb_modem_wan_parse_devnum_status" in policy
assert "rc_wan_nvram_legacy_int_range_status" in policy
assert "candidate.modem_devnum != 0" in policy
assert "candidate.modem_type" in policy
startup_policy_compact = "".join(policy.split())
assert '#include <ap_mode_read_policy.h>' in policy
assert '-I$(STAGING_DIR)/include/shared' in rc_makefile
wan_host_compile = workflow.split(
    "name: Compile and run WAN IPv4 startup snapshot policy regression", 1)[1].split(
    "name:", 1)[0]
assert "-I trunk/user/shared/src" in wan_host_compile
assert "-DUSE_USB_SUPPORT" in wan_host_compile
route_read = 'rc_wan_nvram_copy_value(get_value,context,"wan_route_x",route_mode,sizeof(route_mode))'
route_parse = "rc_ap_mode_read_status(1,0,route_mode,&candidate.is_ap_mode)"
assert route_read in startup_policy_compact and route_parse in startup_policy_compact
assert startup_policy_compact.index(route_read) < startup_policy_compact.index(route_parse)
assert startup_policy_compact.index(route_parse) < startup_policy_compact.index("proto_name,candidate.proto")
assert "test_missing_route_selector_preserves_router_default" in test
assert "test_ap_mode_snapshot_skips_wan_only_values" in test
assert "test_route_selector_read_failure_closes_and_clears" in test
assert test.count("'\\\\0'") == 0
assert "test_ipoe_auth_mode_uses_startup_transaction" in test
assert "test_ipoe_auth_mode_failure_invalidates_startup_tuple" in test
assert "test_missing_optional_mode_values_preserve_zero_default" in test
assert "test_usb_modem_identity_uses_startup_transaction" in test
assert "test_wired_startup_skips_unused_modem_type" in test
assert "test_modem_identity_read_failure_discards_startup_tuple" in test
assert "test_modem_type_read_failure_discards_startup_tuple" in test
assert "test_modem_type_keeps_legacy_numeric_prefix" in test
assert "test_missing_modem_type_defaults_to_zero" in test
assert "get_wan_unit_proto_checked_status(unit, &wan_proto)" not in start
assert not re.search(r'get_wan_unit_value_copy_status\s*\(\s*unit\s*,\s*"ifname"', start)
assert not re.search(r'get_wan_unit_value_int_status\s*\(\s*unit\s*,\s*"(?:mtu|pppoe_man)"', start)
snapshot_declaration = "struct wan_ipv4_startup_snapshot startup_snapshot;"
snapshot_read = "wan_ipv4_startup_snapshot_read(0, &startup_snapshot)"
wan_loop = "for (unit = 0; unit < 1; unit++)"
assert start.count(snapshot_declaration) == 1
assert start.count(snapshot_read) == 1
assert "wan_ipv4_startup_snapshot_read(unit, &startup_snapshot)" not in start
assert start.index(snapshot_declaration) < start.index(snapshot_read) < start.index(wan_loop)
assert start.index(wan_loop) < start.index("wan_ipv4_startup_protocol_parse(")
assert start.index("startup_snapshot.ifname") < start.index("if (!wan_ifname_nvram[0])")
assert "begin_transaction(context)" in policy and "end_transaction(context)" in policy
assert "rc_wan_nvram_copy_value(" in policy and "rc_wan_nvram_parse_int_value(" in policy
assert "candidate.ifname[0] &&" in policy
for name in ("test_startup_tuple_uses_one_transaction", "test_empty_interface_skips_unused_mode_values",
             "test_ppp_mode_failure_closes_and_discards_tuple", "test_close_failure_invalidates_complete_tuple"):
    assert name in test

manual_disconnect = body(source, "manual_wan_disconnect(void)")
manual_disconnect_compact = "".join(manual_disconnect.split())
assert "wan_manual_disconnect_snapshot_read_with(" in manual_disconnect
assert "wan_nvram_transaction_begin_callback" in manual_disconnect
assert "wan_nvram_transaction_get_callback" in manual_disconnect
assert "wan_nvram_transaction_end_callback" in manual_disconnect
assert "snapshot.is_ap_mode" in manual_disconnect
assert "snapshot.modem_devnum" in manual_disconnect
assert "snapshot.modem_type" in manual_disconnect
assert "snapshot.wan_proto" in manual_disconnect
assert "get_ap_mode_status(" not in manual_disconnect
assert "get_usb_modem_wan_status(" not in manual_disconnect
assert "get_wan_unit_proto_checked_status(" not in manual_disconnect
assert "get_wan_modem_is_ndis_status(" not in manual_disconnect
assert "rc_wan_nvram_modem_is_ndis_status(0,snapshot.modem_type,&is_ndis_modem)" in manual_disconnect_compact
manual_policy_compact = "".join(policy.split())
assert "structwan_manual_disconnect_snapshot" in manual_policy_compact
assert '"wan_route_x"' in manual_policy_compact
assert "usb_modem_wan_format_nvram_key(unit,modem_key,sizeof(modem_key))" in manual_policy_compact
assert 'modem_key,modem_dev_text,sizeof(modem_dev_text)' in manual_policy_compact
assert '"modem_type",modem_type_text,sizeof(modem_type_text)' in manual_policy_compact
assert 'proto_name,proto_text,sizeof(proto_text)' in manual_policy_compact
assert "end_transaction(context)" in manual_policy_compact
for name in (
    "test_manual_disconnect_modem_transport_uses_one_transaction",
    "test_manual_disconnect_wired_protocol_uses_one_transaction",
    "test_manual_disconnect_ap_mode_skips_selectors",
    "test_manual_disconnect_snapshot_read_failure_closes_and_discards",
    "test_manual_disconnect_snapshot_close_failure_discards",
):
    assert name in test
link_restore = body(source, "notify_on_wan_ether_link_restored(void)")
link_restore_compact = "".join(link_restore.split())
assert "wan_ether_link_restore_snapshot_read_with(" in link_restore
assert "wan_nvram_transaction_begin_callback" in link_restore
assert "wan_nvram_transaction_get_callback" in link_restore
assert "wan_nvram_transaction_end_callback" in link_restore
assert "snapshot.wan_proto" in link_restore
assert "snapshot.manual_dhcp_disabled" in link_restore
assert "is_usbnet_interface(snapshot.transport_ifname)" in link_restore
for legacy_reader in (
    "get_wan_unit_proto_checked_status(",
    "get_nvram_match_checked_status(",
    "get_wan_unit_value_copy_status(",
):
    assert legacy_reader not in link_restore
restore_snapshot_call = "status=wan_ether_link_restore_snapshot_read_with("
restore_failure_gate = "if(status!=0)"
restore_static_gate = "if(snapshot.wan_proto==IPV4_WAN_PROTO_IPOE_STATIC)"
restore_manual_gate = "if(snapshot.manual_dhcp_disabled)"
restore_transport_gate = "if(is_usbnet_interface(snapshot.transport_ifname))"
restore_wisp = "get_wan_wisp_active_status("
restore_renew = "renew_udhcpc_wan(unit)"
assert (
    restore_snapshot_call in link_restore_compact and
    restore_failure_gate in link_restore_compact and
    restore_static_gate in link_restore_compact and
    restore_manual_gate in link_restore_compact and
    restore_transport_gate in link_restore_compact and
    link_restore_compact.index(restore_snapshot_call) <
    link_restore_compact.index(restore_failure_gate) <
    link_restore_compact.index(restore_static_gate) <
    link_restore_compact.index(restore_manual_gate) <
    link_restore_compact.index(restore_transport_gate) <
    link_restore_compact.index(restore_wisp) <
    link_restore_compact.index(restore_renew)
)
link_policy_compact = "".join(policy.split())
for selector in ('"wan%d_proto"', '"x_DHCPClient"', '"wan%d_ifname_t"'):
    assert selector in link_policy_compact
assert "rc_wan_nvram_match_status(0,manual_dhcp_text,\"0\",&candidate.manual_dhcp_disabled)" in link_policy_compact
assert "end_transaction(context)" in link_policy_compact
for name in (
    "test_link_restore_dhcp_snapshot_uses_one_transaction",
    "test_link_restore_manual_dhcp_disabled_skips_interface",
    "test_link_restore_static_protocol_skips_dhcp_selectors",
    "test_link_restore_selector_read_failure_closes_and_discards",
    "test_link_restore_snapshot_close_failure_discards",
):
    assert name in test and name + "();" in test
static_snapshot = body(source, "wan_static_ipv4_snapshot(int unit,")
static_signature_start = source.index("wan_static_ipv4_snapshot(int unit,")
static_signature = source[static_signature_start:source.index("{", static_signature_start)]
static_snapshot_code = "".join(static_snapshot.split())
assert "const struct wan_ipv4_startup_snapshot *startup_snapshot" in static_signature
assert "int *man_mtu" in static_signature
assert "struct rc_wan_nvram_snapshot_field fields[8];" in static_snapshot
assert '"wan_route_x"' in static_snapshot_code
assert '"wan%d_proto",unit' in static_snapshot_code
assert '"wan%d_ifname",unit' in static_snapshot_code
assert 'fields[4].param_name="wan_route_x";' in static_snapshot_code
assert "fields[5].param_name=wan_proto_key;" in static_snapshot_code
assert "fields[6].param_name=wan_ifname_key;" in static_snapshot_code
# The base snapshot contains seven fields; optional MAN MTU extends it to eight.
assert "unsignedintfield_count=7,i;" in static_snapshot_code
assert '"wan%d_man_mtu",unit' in static_snapshot_code
assert "fields[7].param_name=man_mtu_key;" in static_snapshot_code
assert "fields[7].destination=man_mtu_text;" in static_snapshot_code
assert "field_count=8;" in static_snapshot_code
assert "rc_wan_nvram_copy_snapshot(fields,field_count," in static_snapshot_code
identity_check = "status=wan_ipv4_startup_identity_matches(startup_snapshot,wan_route_text,wan_proto_text,wan_ifname_text);"
mtu_parse = "rc_wan_nvram_parse_snapshot_int_field(fields,field_count,7,man_mtu)"
assert identity_check in static_snapshot_code
assert mtu_parse in static_snapshot_code
assert static_snapshot_code.index("rc_wan_nvram_copy_snapshot(") < static_snapshot_code.index(identity_check) < static_snapshot_code.index(mtu_parse)
assert "for(i=0;i<field_count;++i)" in static_snapshot_code
assert "test_startup_identity_matches_same_generation" in test
assert "test_startup_identity_rejects_changed_route_protocol_or_interface" in test
assert "test_startup_identity_rejects_invalid_arguments" in test

launch_wanx = "".join(body(source, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,").split())
assert "if(!startup_snapshot||!startup_snapshot->proto[0]||!startup_snapshot->ifname[0])" in launch_wanx
assert 'snapshot_status=wan_static_ipv4_snapshot(unit,"man_ipaddr","man_netmask",startup_snapshot,' in launch_wanx
assert "lan_addr,sizeof(lan_addr),lan_mask,sizeof(lan_mask),&man_mtu);" in launch_wanx
assert 'get_wan_unit_value_int_status(unit,"man_mtu",&man_mtu)' not in launch_wanx
assert launch_wanx.index("snapshot_status=wan_static_ipv4_snapshot(") < launch_wanx.index("if(snapshot_status!=0)") < launch_wanx.index("start_udhcpc_wan(")
assert source.count("launch_wanx(wan_ifname, unit, 0, 0, &startup_snapshot);") == 1
assert source.count("launch_wanx(wan_ifname, unit, 0, 1, &startup_snapshot);") == 2
assert source.count("launch_wanx(wan_ifname, unit, !i_pppoe, 0, &startup_snapshot);") == 1
assert 'wan_static_ipv4_snapshot(unit,"ipaddr","netmask",&startup_snapshot,' in start_compact
snapshot_parser = body(nvram_policy, "rc_wan_nvram_parse_snapshot_int_field(")
assert "rc_wan_nvram_parse_int_value(" in snapshot_parser
assert "fields[i].destination[0] = '\\0';" in snapshot_parser
assert "test_transactional_man_ipv4_snapshot_includes_mtu" in nvram_test
assert "test_transactional_man_ipv4_snapshot_includes_mtu();" in nvram_test
print("WAN IPv4 coherent startup snapshot source contract: PASS")
