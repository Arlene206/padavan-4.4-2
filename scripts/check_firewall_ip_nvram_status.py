#!/usr/bin/env python3
"""Ensure firewall IP and scheduled-filter inputs are checked before rule generation."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/firewall_ex.c").read_text()
RC_SOURCE = (ROOT / "trunk/user/rc/src/rc.c").read_text()
RC_HEADER = (ROOT / "trunk/user/rc/src/rc.h").read_text()
POLICY = (ROOT / "trunk/user/rc/src/firewall_nvram_match_policy.h").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/firewall_nvram_match_policy.c").read_text()
MANGLE_POLICY = (ROOT / "trunk/user/rc/src/firewall_mangle_ttl_policy.h").read_text()
MANGLE_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_mangle_ttl_policy.c").read_text()
RP_FILTER_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_rp_filter_policy.c").read_text()
LAN_IPV4_POLICY = (ROOT / "trunk/user/rc/src/firewall_lan_ipv4_snapshot_policy.h").read_text()
LAN_IPV4_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_lan_ipv4_snapshot_policy.c").read_text()
WAN_IPV4_POLICY = (ROOT / "trunk/user/rc/src/firewall_wan_ipv4_snapshot_policy.h").read_text()
WAN_IPV4_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_wan_ipv4_snapshot_policy.c").read_text()
VTS_LPORT_POLICY = (ROOT / "trunk/user/rc/src/firewall_vts_lport_policy.h").read_text()
VTS_LPORT_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_vts_lport_policy.c").read_text()
SCHEDULE_POLICY = (ROOT / "trunk/user/rc/src/firewall_filter_policy.h").read_text()
SCHEDULE_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_filter_policy.c").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    position = opening
    while position < len(source):
        char = source[position]
        following = source[position + 1] if position + 1 < len(source) else ""
        if state == "code":
            if char == "/" and following == "*":
                state = "block"
                position += 2
                continue
            if char == "/" and following == "/":
                state = "line"
                position += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:position]
        elif state == "quote":
            if char == chr(92):
                position += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and following == "/":
            state = "code"
            position += 2
            continue
        position += 1
    raise AssertionError(f"unterminated function: {signature}")



# IPv6 logging chain state comes from the caller's chain-name snapshot.
ipv6_filter = body(SOURCE, "ip6t_filter_rules(char *man_if")
assert "is_logaccept = (strcmp(logaccept, IPT_CHAIN_NAME_LOG_ACCEPT) == 0) ? 1 : 0;" in ipv6_filter
assert ipv6_filter.index("is_logaccept =") < ipv6_filter.index("if (is_logaccept)")
for signature in ("include_vts_filter(FILE *fp", "include_vts_nat(FILE *fp"):
    vts = body(SOURCE, signature)
    assert "char *protono = NULL" in vts
    assert vts.index("protono = portrange_conv(") < vts.index("firewall_ip_protocol_number_is_safe(protono)")

startup = body(SOURCE, "start_firewall_ex_locked(void)")
# LAN address and netmask must be copied as one NVRAM generation.
lan_snapshot_call = "firewall_lan_ipv4_snapshot_read("
lan_snapshot_position = startup.index(lan_snapshot_call)
lan_snapshot_gate = startup.index("if (status != 0)", lan_snapshot_position)
assert lan_snapshot_position < lan_snapshot_gate < startup.index("ipt_raw_rules();")
assert 'firewall_read_string_setting_copy_status(\n\t\t"lan_ipaddr"' not in startup
assert 'firewall_read_string_setting_copy_status(\n\t\t"lan_netmask"' not in startup
assert 'fields[0].param_name = "lan_ipaddr";' in LAN_IPV4_POLICY
assert 'fields[1].param_name = "lan_netmask";' in LAN_IPV4_POLICY
for marker in (
    "test_lan_address_and_netmask_share_one_generation",
    "test_each_read_failure_closes_and_discards_pair",
    "test_begin_end_and_truncation_failures_do_not_publish",
):
    assert marker in LAN_IPV4_TEST and marker + "();" in LAN_IPV4_TEST

# The global MAN endpoint address belongs to the WAN identity generation.
assert 'firewall_read_string_setting_copy_status(\n\t\t"wanx_ipaddr"' not in startup
assert 'snprintf(man_ip, sizeof(man_ip), "%s", wan_ipv4_snapshot.man_ipaddr);' in startup

wan_snapshot_call = "firewall_wan_ipv4_snapshot_read("
wan_position = startup.index(wan_snapshot_call)
wan_failure = startup.index("if (status != 0)", wan_position)
wan_proto_parse = startup.index("wan_ipv4_startup_protocol_parse(wan_ipv4_snapshot.proto,")
wan_proto_status = startup.index("firewall_nvram_wan_proto_status(status, wan_proto, &wan_proto);", wan_proto_parse)
assert wan_position < wan_failure < wan_proto_parse < wan_proto_status
assert wan_proto_status < startup.index("is_need_tcp_mss_wan(")
assert 'get_wan_unit_value_copy_status(\n\t\tunit, "ipaddr"' not in startup
assert "get_wan_unit_proto_checked_status(unit, &wan_proto)" not in startup
assert 'get_wan_unit_value_copy_status(\n\t\tunit, "ifname"' not in startup
assert 'get_wan_unit_value_copy_status(\n\t\tunit, "ifname_t"' not in startup
assert 'get_wan_unit_value_int_status(unit, "pppoe_man", &pppoe_man)' not in startup
assert 'snprintf(man_if, sizeof(man_if), "%s", wan_ipv4_snapshot.man_ifname);' in startup
assert 'snprintf(wan_if, sizeof(wan_if), "%s", wan_ipv4_snapshot.wan_ifname);' in startup
assert 'wan_ipv4_snapshot.pppoe_man, &pppoe_man' in startup
for index, key in enumerate(("ipaddr_name", "proto_name", "man_ifname_name", "wan_ifname_name", "pppoe_man_name")):
    assert 'fields[%d].param_name = %s;' % (index, key) in WAN_IPV4_POLICY
assert 'fields[5].param_name = "wanx_ipaddr";' in WAN_IPV4_POLICY
for key in ("wan%d_ipaddr", "wan%d_proto", "wan%d_ifname", "wan%d_ifname_t", "wan%d_pppoe_man", "wanx_ipaddr"):
    assert '"' + key + '"' in WAN_IPV4_POLICY
for marker in ("test_wan_firewall_tuple_shares_one_generation",
               "test_each_read_failure_closes_and_discards_the_pair",
               "test_begin_and_end_failures_do_not_publish_partial_data",
               "test_oversized_fields_fail_and_discard_the_tuple",
               "test_invalid_pppoe_man_selector_is_rejected_when_used"):
    assert marker in WAN_IPV4_TEST and marker + "();" in WAN_IPV4_TEST

# The three firewall logging flags must share one checked NVRAM snapshot.
log_reader = body(SOURCE, "firewall_read_log_mode_settings(")
assert 'nvram_get_checked("fw_log_x", &value)' in log_reader
assert log_reader.count('nvram_get_checked("fw_log_x", &value)') == 1
assert "firewall_nvram_log_mode_status(" in log_reader
startup_compact = "".join(startup.split())
log_call = ("firewall_read_log_mode_settings("
            "&is_fw_log_accept,&is_fw_log_drop,&is_fw_log_both)")
assert startup_compact.count(log_call) == 1
assert startup_compact.index(log_call) < startup_compact.index("ipt_raw_rules();")
assert 'firewall_read_match_setting("fw_log_x"' not in startup
for marker in ("test_log_mode_snapshot_uses_one_value_for_all_flags",
               "test_log_mode_snapshot_errors_preserve_all_outputs"):
    assert marker in TEST and marker + "();" in TEST

# The transactional LAN pair and remaining WAN/MAN addresses are copied
# before the first firewall/rp_filter side effect.
first_network_write = startup.index("set_interface_conf_int(")
assert lan_snapshot_position < first_network_write
assert wan_position < first_network_write
assert 'fields[5].param_name = "wanx_ipaddr";' in WAN_IPV4_POLICY
assert 'fields[0].param_name = "lan_ipaddr";' in LAN_IPV4_POLICY
assert 'fields[1].param_name = "lan_netmask";' in LAN_IPV4_POLICY

assert "firewall_nvram_copy_string_status" in POLICY
for marker in (
    "test_checked_string_copy_preserves_present_and_missing_values",
    "test_checked_string_copy_fails_closed_on_backend_and_invalid_results",
    "test_checked_string_copy_rejects_truncation_and_invalid_arguments",
):
    assert marker in TEST and marker + "();" in TEST
# The configured IPTV interface participates in IPv4 mangle TTL policy.
# Do not silently fall back to MAN when a checked NVRAM read fails.
mangle = body(SOURCE, "ipt_mangle_rules(const char *man_if")
viptv_position = mangle.index("firewall_read_string_setting_copy_status(")
viptv_call_end = mangle.index(";", viptv_position)
viptv_call = mangle[viptv_position:viptv_call_end]
assert '"viptv_ifname"' in viptv_call
assert "viptv_iflast" in viptv_call
assert 'nvram_safe_get("viptv_ifname")' not in mangle
assert "char viptv_iflast[16]" in mangle
assert viptv_position < mangle.index("fput_int(")
assert viptv_position < mangle.index('module_smart_load("iptable_mangle"')
assert viptv_position < mangle.index("firewall_open_rule_file(ipt_file")
viptv_gate = mangle[viptv_position:viptv_position + 240]
assert 'firewall_mangle_snapshot_check("viptv_ifname", status) != 0' in viptv_gate
assert "return;" in viptv_gate
mangle_compact = "".join(mangle.split())
viptv_probe = "firewall_rp_filter_interface_is_present(viptv_iflast,&viptv_if_present)"
assert viptv_probe in mangle_compact
viptv_probe_at = mangle_compact.index(viptv_probe)
assert (mangle_compact.index("firewall_read_string_setting_copy_status(") <
        viptv_probe_at < mangle_compact.index("fput_int("))
presence_gate_end = mangle_compact.index("if(i_wan_ttl_value>1)", viptv_probe_at)
presence_gate = mangle_compact[viptv_probe_at:presence_gate_end]
assert "if(status!=0)" in presence_gate
assert "firewall_core_restore_transaction.failed=1;" in presence_gate
assert "errno=status;" in presence_gate
assert "if(viptv_if_present)" in mangle_compact
assert "is_interface_exist(" not in mangle
assert ("test_interface_presence_distinguishes_absence_from_probe_failure" in RP_FILTER_TEST
        and "test_interface_presence_distinguishes_absence_from_probe_failure();" in RP_FILTER_TEST)


# Failed mangle preflights must abort the enclosing multi-table restore.
mangle_snapshot = body(SOURCE, "ipt_mangle_rules(const char *man_if")
snapshot_helper = body(SOURCE, "firewall_mangle_snapshot_check(const char *setting, int read_status)")
assert "firewall_mangle_snapshot_failure_status(" in snapshot_helper
assert "&firewall_core_restore_transaction.failed" in snapshot_helper
assert "errno = status;" in snapshot_helper
mangle_compact = "".join(mangle_snapshot.split())
for read_call, setting in (
    ('firewall_read_integer_setting("wan_ttl_fix",0,&i_wan_ttl_fix)', "wan_ttl_fix"),
    ('firewall_read_integer_setting("wan_ttl_value",0,&i_wan_ttl_value)', "wan_ttl_value"),
    ('firewall_read_string_setting_copy_status("viptv_ifname",viptv_iflast,sizeof(viptv_iflast))', "viptv_ifname"),
):
    read_at = mangle_compact.index(read_call)
    gate_at = mangle_compact.index(
        f'if(firewall_mangle_snapshot_check("{setting}",status)!=0)return;', read_at)
    assert read_at < gate_at

# Multicast is captured by the caller's shared NVRAM transaction, not reread
# inside this builder. Keep the contract aligned with that single generation.
assert "shared_snapshot->multicast_enabled" in mangle_compact
assert 'firewall_read_match_setting("mr_enable_x","1",0,&is_multicast_enabled)' not in mangle_compact
assert '"mr_enable_x"' not in mangle_compact
assert "firewall_mangle_snapshot_failure_status" in MANGLE_POLICY
for marker in (
    "test_snapshot_success_preserves_transaction_state",
    "test_snapshot_read_errors_abort_the_enclosing_transaction",
):
    assert marker in MANGLE_TEST and marker + "();" in MANGLE_TEST
assert "firewall_mangle_snapshot_failure_status(EACCES,&failed)==EACCES" in "".join(MANGLE_TEST.split())
assert "firewall_mangle_snapshot_failure_status(-1,&failed)==EIO" in "".join(MANGLE_TEST.split())
mangle_caller = body(SOURCE, "start_firewall_ex_locked(void)")
mangle_caller_compact = "".join(mangle_caller.split())
shared_snapshot_at = mangle_caller_compact.index("firewall_filter_shared_snapshot_read(")
shared_snapshot_gate_at = mangle_caller_compact.index("if(status!=0)", shared_snapshot_at)
mangle_call_at = mangle_caller_compact.index(
    "ipt_mangle_rules(man_if,wan_if,i_use_man,&filter_shared_snapshot)")
mangle_gate_at = mangle_caller_compact.index(
    "if(!firewall_restore_transaction_ok(&firewall_core_restore_transaction))",
    mangle_call_at)
mangle_nat_at = mangle_caller_compact.index("ipt_nat_rules(", mangle_call_at)
assert (shared_snapshot_at < shared_snapshot_gate_at < mangle_call_at <
        mangle_gate_at < mangle_nat_at)


# Virtual-server destination addresses must not turn NVRAM backend failures
# into empty values and silently omit configured port-forward/filter rules.
ip_reader = body(SOURCE, "ip_conv(const char *ip_name, int idx)")
assert "firewall_read_indexed_string_setting(ip_name, idx, &value)" in ip_reader
assert "nvram_safe_get(" not in ip_reader
for signature in (
    "include_vts_filter(FILE *fp, char *lan_ip",
    "include_vts_nat(FILE *fp, int num_entries)",
):
    emitter = body(SOURCE, signature)
    read_value = emitter.index('ip_conv("vts_ipaddr_x", i)')
    null_gate = emitter.index("if (!dstip)", read_value)
    invalid_gate = emitter.index("if (!firewall_ipv4_address_is_safe(dstip))", null_gate)
    assert read_value < null_gate < invalid_gate
    assert "return -1;" in emitter[null_gate:invalid_gate]
    assert "return 0;" in emitter
    assert "refusing incomplete" in emitter[null_gate:invalid_gate]
filter_builder = body(SOURCE, "ipt_filter_rules(char *man_if")
remote_read = ('firewall_read_optional_ipv4_setting(\n'
               '\t\t\t"ip6_6in4_remote", tun_remote, sizeof(tun_remote))')
remote_read_at = filter_builder.index(remote_read)
remote_error_at = filter_builder.index("if (ret != 0)", remote_read_at)
remote_return_at = filter_builder.index("return firewall_restore_transaction_encode_builder_error(ret);", remote_error_at)
filter_open_at = filter_builder.index('firewall_open_rule_file(ipt_file, "IPv4 filter")')
assert 'char tun_remote[16] = "";' in filter_builder
assert 'if (!is_ping_enabled && ipv6_type == IPV6_6IN4)' in filter_builder
assert remote_read_at < remote_error_at < remote_return_at < filter_open_at
assert 'nvram_safe_get("ip6_6in4_remote")' not in filter_builder
assert "firewall_ipv4_address_is_safe(tun_remote)" in filter_builder
for marker in ("test_optional_ipv4_copy_preserves_present_and_missing_values",
               "test_optional_ipv4_copy_fails_closed_on_backend_and_invalid_results",
               "test_optional_ipv4_copy_disables_oversized_values"):
    assert marker in TEST and marker + "();" in TEST
assert filter_builder.count("vts_status = include_vts_filter(") == 2
assert filter_builder.count("if (vts_status != 0)") == 2
for gate in (position for position in range(len(filter_builder))
             if filter_builder.startswith("if (vts_status != 0)", position)):
    cleanup = filter_builder[gate:gate + 650]
    assert "(void)fclose(fp);" in cleanup
    assert "firewall_abort_core_restore_after_staging_failure();" in cleanup
    assert "(void)firewall_remove_rule_file(ipt_file, \"Firewall rule file\");" in cleanup
    assert "return -1;" in cleanup
nat_builder = body(SOURCE, "ipt_nat_rules(char *man_if")
assert "int vts_status, saved_errno;" in nat_builder
assert "vts_status = include_vts_nat(fp, i_vts_count);" in nat_builder
assert "if (vts_status != 0)" in nat_builder
nat_gate = nat_builder.index("if (vts_status != 0)")
nat_cleanup = nat_builder[nat_gate:nat_gate + 650]
assert "(void)fclose(fp);" in nat_cleanup
assert "firewall_abort_core_restore_after_staging_failure();" in nat_cleanup
assert "(void)firewall_remove_rule_file(ipt_file, \"Firewall rule file\");" in nat_cleanup
assert "return -1;" in nat_cleanup
assert "firewall_nvram_string_value_status" in POLICY
for marker in (
    "test_checked_string_resolver_preserves_missing_default",
    "test_checked_string_resolver_rejects_backend_and_malformed_results",
):
    assert marker in TEST and marker + "();" in TEST


# Optional VTS translation ports must distinguish absence from an NVRAM fault.
assert "firewall_vts_lport_read_status" in VTS_LPORT_POLICY
for marker in (
    "test_missing_optional_translation_port_keeps_external_port_fallback",
    "test_empty_and_configured_translation_values",
    "test_nvram_read_errors_never_become_missing_values",
    "test_malformed_reader_results_are_rejected",
):
    assert marker in VTS_LPORT_TEST and marker + "();" in VTS_LPORT_TEST
for signature, ruleset in (
    ("include_vts_filter(FILE *fp, char *lan_ip", "filter"),
    ("include_vts_nat(FILE *fp, int num_entries)", "NAT"),
):
    emitter = body(SOURCE, signature)
    compact_emitter = "".join(emitter.split())
    read_lport = compact_emitter.index(
        'firewall_read_indexed_string_setting_with_presence("vts_lport_x",i')
    classify_lport = compact_emitter.index("firewall_vts_lport_read_status(", read_lport)
    failure_gate = compact_emitter.index("if(lport_status!=0)", classify_lport)
    failure_return = compact_emitter.index("return-1;", failure_gate)
    use_lport = compact_emitter.index('lport=has_lport?lport_value:"";', failure_return)
    assert read_lport < classify_lport < failure_gate < failure_return < use_lport
    assert "refusing incomplete IPv4 " + ruleset + " ruleset" in emitter
    assert "portrange_conv(\"vts_lport_x\"" not in compact_emitter


# Checked VTS conversion reads must abort an incomplete IPv4 table instead of
# silently omitting an entry (which can fall through to the DMZ catch-all).
# Invalid optional source-range syntax remains a distinct, legacy skip case.
for signature in (
    "include_vts_filter(FILE *fp, char *lan_ip",
    "include_vts_nat(FILE *fp, int num_entries)",
):
    emitter = body(SOURCE, signature)
    compact_emitter = "".join(emitter.split())
    assert "errno=0;srcip=iprange_ex_conv(\"vts_srcip_x\",i);" in compact_emitter
    assert "firewall_vts_optional_parse_read_status(srcip!=NULL,saved_errno)" in compact_emitter
    assert "errno=0;proto=proto_conv(\"vts_proto_x\",i);" in compact_emitter
    assert "errno=0;port=portrange_conv(\"vts_port_x\",i);" in compact_emitter
    assert "errno=0;protono=portrange_conv(\"vts_protono_x\",i);" in compact_emitter
    assert compact_emitter.count("firewall_vts_required_read_status(") == 3
    assert compact_emitter.count("if(proto_status!=0)") >= 4
    assert compact_emitter.count("errno=proto_status;return-1;") >= 4
    assert "refusing incomplete IPv4 ruleset" in emitter
assert "firewall_vts_required_read_status" in VTS_LPORT_POLICY
assert "firewall_vts_optional_parse_read_status" in VTS_LPORT_POLICY
for marker in (
    "test_virtual_server_required_fields_fail_on_checked_read_errors",
    "test_virtual_server_optional_source_range_preserves_invalid_value_skip",
):
    assert marker in VTS_LPORT_TEST and marker + "();" in VTS_LPORT_TEST


# VPN server subnet data influences MASQUERADE routes. Its complete tuple is
# captured before host-network side effects and consumed without builder rereads.
VPN_POLICY = (ROOT / "trunk/user/rc/src/firewall_vpn_snapshot_policy.h").read_text()
startup = body(SOURCE, "start_firewall_ex_locked(void)")
nat_builder = body(SOURCE, "ipt_nat_rules(char *man_if")
assert "firewall_vpn_snapshot_read(" in startup
assert "firewall_vpn_snapshot_read(" in VPN_POLICY
assert "vpn_snapshot->vpns_vnet" in nat_builder
assert "memcpy(vpns_vnet, vpn_snapshot->vpns_vnet, sizeof(vpns_vnet));" in nat_builder
assert "char vpns_vnet[16]" in nat_builder
assert 'firewall_read_string_setting_copy_status(\n\t\t"vpns_vnet"' not in nat_builder
assert 'nvram_safe_get("vpns_vnet")' not in nat_builder
assert "ip2class(vpns_vnet, VPN_SERVER_SUBNET_MASK, vpn_net, sizeof(vpn_net));" in nat_builder
assert "firewall_nvram_ipv4_address_is_valid(candidate.vpns_vnet)" in VPN_POLICY
assert "if (status != 0)" in VPN_POLICY
assert "end_transaction(context)" in VPN_POLICY
assert "test_vpns_vnet_requires_strict_ipv4_address" in TEST
assert "test_vpns_vnet_requires_strict_ipv4_address();" in TEST
assert ("test_vpns_vnet_snapshot_preserves_missing_and_rejects_read_errors" in TEST
        and "test_vpns_vnet_snapshot_preserves_missing_and_rejects_read_errors();" in TEST)


# Persistent clock writes must distinguish a missing setting from an NVRAM
# transport failure. Missing retains the legacy enabled default, explicit 0
# disables writes, and any backend error aborts before file creation.
rc_source = (ROOT / "trunk/user/rc/src/rc.c").read_text()
storage_save = body(rc_source, "storage_save_time(time_t delta)")
storage_compact = "".join(storage_save.split())
assert 'nvram_get_checked("stime_stored",&stored_value)' in storage_compact
assert ("firewall_nvram_not_zero_status(api_result,read_errno,stored_value,1,&store_enabled)"
        in storage_compact)
assert 'nvram_match("stime_stored","0")' not in storage_compact
read_at = storage_compact.index('nvram_get_checked("stime_stored",&stored_value)')
read_gate_at = storage_compact.index("if(read_status!=0)", read_at)
disabled_at = storage_compact.index("if(!store_enabled)", read_gate_at)
write_at = storage_compact.index("mkstemp(temp_path)", disabled_at)
assert read_at < read_gate_at < disabled_at < write_at
assert "test_storage_time_persistence_gate_preserves_legacy_absence_and_fails_closed" in TEST
assert ("test_storage_time_persistence_gate_preserves_legacy_absence_and_fails_closed();"
        in TEST)

# Rule-file unlink failures remain owned by the firewall transaction.
remove_helper = body(SOURCE, "firewall_remove_rule_file(char *path")
assert "firewall_rule_file_remove(path)" in remove_helper
assert "firewall_restore_transaction_retain_cleanup_path" in remove_helper
assert "cleanup_untracked = 1" in remove_helper
assert "firewall_restore_transaction_cleanup_snapshots" in remove_helper
assert "firewall_rule_file_remove(ipt_file)" not in SOURCE
assert SOURCE.count("firewall_remove_rule_file(ipt_file,") >= 15
open_helper = body(SOURCE, "firewall_open_rule_file(char *path")
assert "if (path && path[0])" in open_helper
assert "firewall_remove_rule_file(path, operation)" in open_helper
finish_helper = body(SOURCE, "firewall_finish_rule_file(FILE *fp")
assert "if (path && path[0])" in finish_helper
assert "firewall_remove_rule_file(path, operation)" in finish_helper
assert "cleanup_untracked" in (ROOT / "trunk/user/rc/src/firewall_restore_transaction.h").read_text()


# Rule-builder errors must be sticky alongside iptables-restore failures. Positive
# return values from filter builders are module bitmasks, not error codes.
RESTORE_TX = (ROOT / "trunk/user/rc/src/firewall_restore_transaction.h").read_text()
RESTORE_TX_TEST = (ROOT / "trunk/user/rc/src/tests/firewall_restore_transaction.c").read_text()
assert "firewall_restore_transaction_encode_builder_error" in RESTORE_TX
assert "firewall_restore_transaction_record_builder_status" in RESTORE_TX
assert "test_builder_status_records_failures_without_confusing_module_masks();" in RESTORE_TX_TEST
assert "test_builder_failure_aborts_prior_table_restores();" in RESTORE_TX_TEST
for signature in ("ipt_filter_rules(char *man_if", "ip6t_filter_rules(char *man_if"):
    builder = body(SOURCE, signature)
    assert "return firewall_restore_transaction_encode_builder_error(ret);" in builder
    assert "return ret;" in builder.split("return firewall_restore_transaction_encode_builder_error(ret);")[-1]
nat_builder = body(SOURCE, "ipt_nat_rules(char *man_if")
assert "return firewall_restore_transaction_encode_builder_error(firewall_status);" in nat_builder
assert "return firewall_restore_transaction_encode_builder_error(EINVAL);" in nat_builder

startup = body(SOURCE, "start_firewall_ex_locked(void)")
for function in ("ipt_nat_rules(", "ipt_filter_rules(", "ip6t_filter_rules("):
    call_at = startup.index("builder_result = " + function)
    errno_at = startup.index("builder_errno = errno;", call_at)
    record_at = startup.index("firewall_restore_transaction_record_builder_status(", errno_at)
    failure_at = startup.index("if (builder_error != 0)", record_at)
    assert call_at < errno_at < record_at < failure_at
assert startup.count("builder_result = ipt_nat_rules(") == 1
assert startup.count("builder_result = ipt_filter_rules(") == 1
assert startup.count("builder_result = ip6t_filter_rules(") == 1
assert startup.count("status = rc_first_service_start_status(status, builder_error);") == 3


# Boot readiness and default IPv4 tables consume one atomic pair of NVRAM
# enable flags. No second read may split their configuration generation.
default_filter = body(SOURCE, "ipt_filter_default_with_snapshot(int is_fw_enabled)")
default_nat = body(SOURCE, "ipt_nat_default_with_snapshot(int is_nat_enabled)")
filter_wrapper = body(SOURCE, "ipt_filter_default(void)")
nat_wrapper = body(SOURCE, "ipt_nat_default(void)")
boot_reader = body(RC_SOURCE, "rc_read_firewall_boot_enabled_snapshot(int *firewall_enabled, int *nat_required)")
begin_reader = body(RC_SOURCE, "rc_firewall_boot_nvram_transaction_begin(void *context)")
get_reader = body(RC_SOURCE, "rc_firewall_boot_nvram_transaction_get(void *context, const char *param_name,")
end_reader = body(RC_SOURCE, "rc_firewall_boot_nvram_transaction_end(void *context)")
boot = body(RC_SOURCE, "init_router(void)")
assert 'fields[0].param_name = "fw_enable_x";' in boot_reader
assert 'fields[1].param_name = "wan_nat_x";' in boot_reader
assert "rc_wan_nvram_copy_snapshot(" in boot_reader
assert "firewall_nvram_boot_enabled_snapshot_status(" in boot_reader
assert "rc_firewall_boot_nvram_transaction_begin" in boot_reader
assert "rc_firewall_boot_nvram_transaction_get" in boot_reader
assert "rc_firewall_boot_nvram_transaction_end" in boot_reader
assert "nvram_transaction_begin((struct nvram_transaction *)context)" in begin_reader
assert "nvram_transaction_get((struct nvram_transaction *)context," in get_reader
assert "nvram_transaction_end((struct nvram_transaction *)context)" in end_reader
assert "firewall_nvram_boot_enabled_snapshot_status" in POLICY
assert "test_boot_enabled_snapshot_uses_one_exact_pair" in TEST
assert "test_boot_enabled_snapshot_uses_one_exact_pair();" in TEST
assert "test_boot_enabled_snapshot_fails_closed_as_a_pair" in TEST
assert "test_boot_enabled_snapshot_fails_closed_as_a_pair();" in TEST
assert "is_fw_enabled != 0 && is_fw_enabled != 1" in default_filter
assert 'firewall_read_enabled_setting("fw_enable_x"' not in default_filter
assert "is_nat_enabled != 0 && is_nat_enabled != 1" in default_nat
assert 'firewall_read_enabled_setting("wan_nat_x"' not in default_nat
assert 'firewall_read_enabled_setting("fw_enable_x"' in filter_wrapper
assert "ipt_filter_default_with_snapshot(is_fw_enabled)" in filter_wrapper
assert 'firewall_read_enabled_setting("wan_nat_x"' in nat_wrapper
assert "ipt_nat_default_with_snapshot(is_nat_enabled)" in nat_wrapper
assert "int ipt_nat_default_with_snapshot(int is_nat_enabled);" in RC_HEADER
assert "int ipt_filter_default_with_snapshot(int is_fw_enabled);" in RC_HEADER
assert "nat_restore_status = ipt_nat_default_with_snapshot(nat_required);" in boot
assert "ipv4_filter_status = ipt_filter_default_with_snapshot(firewall_enabled);" in boot
assert "nat_restore_status = ipt_nat_default();" not in boot
assert "ipv4_filter_status = ipt_filter_default();" not in boot
assert boot.count("firewall_snapshot_status = rc_read_firewall_boot_enabled_snapshot(") == 1
assert "firewall_enable_status = firewall_snapshot_status;" in boot
assert "nat_enable_status = firewall_snapshot_status;" in boot
assert "rc_read_firewall_boot_enabled(" not in RC_SOURCE

# URL, MAC and Lightweight Filter schedules share one security boundary:
# checked reads must preserve legacy defaults only for absent keys, invalid
# values must never become unqualified rules, and backend failures must abort
# the incomplete staged ruleset before publication.
schedule_formatter = body(SOURCE, "timematch_conv_values(char *mstr")
schedule_formatter_compact = "".join(schedule_formatter.split())
schedule_guard = "if(!firewall_schedule_is_active(date,time))return0;"
assert schedule_formatter_compact.index("mstr[0]=0;") < schedule_formatter_compact.index(schedule_guard)
assert schedule_formatter_compact.index(schedule_guard) < schedule_formatter_compact.index("strncpy(time_s,time+0,4);")
assert "firewall_schedule_is_active" in SCHEDULE_POLICY
for marker in ("firewall_schedule_date_is_safe", "firewall_schedule_time_is_safe",
               "firewall_schedule_is_active", "firewall_schedule_copy_checked_value"):
    assert marker in SCHEDULE_TEST

# URL filters use checked reads and copy the first shared NVRAM value before
# performing the second lookup.
url_schedule_reader = body(SOURCE, "timematch_conv(char *mstr")
url_schedule_compact = "".join(url_schedule_reader.split())
url_date_read = url_schedule_compact.index(
    "firewall_read_string_setting_with_presence(nv_date,&date_value,&date_present)")
url_date_error = url_schedule_compact.index("if(status!=0)", url_date_read)
url_date_copy = url_schedule_compact.index(
    'firewall_schedule_copy_checked_value(0,date_present,date_value,"1111111",date_buffer,sizeof(date_buffer))',
    url_date_error)
url_time_read = url_schedule_compact.index(
    "firewall_read_string_setting_with_presence(nv_time,&time_value,&time_present)",
    url_date_copy)
url_time_error = url_schedule_compact.index("if(status!=0)", url_time_read)
url_time_copy = url_schedule_compact.index(
    'firewall_schedule_copy_checked_value(0,time_present,time_value,"00002359",time_buffer,sizeof(time_buffer))',
    url_time_error)
url_format = url_schedule_compact.index(
    "returntimematch_conv_values(mstr,date_buffer,time_buffer);", url_time_copy)
assert url_date_read < url_date_error < url_date_copy < url_time_read < url_time_error < url_time_copy < url_format

# Lightweight Filter and indexed MAC schedules use the same bounded
# checked-copy contract as URL schedules. Oversized fields abort the staged
# ruleset instead of being silently interpreted as an inactive filter.
lw_schedule_reader = body(SOURCE, "timematch_lw_filter_conv(char *mstr)")
lw_schedule_compact = "".join(lw_schedule_reader.split())
lw_date_read = lw_schedule_compact.index(
    'firewall_read_string_setting_with_presence("filter_lw_date_x",&date_value,&date_present)')
lw_date_error = lw_schedule_compact.index("if(status!=0)", lw_date_read)
lw_date_copy = lw_schedule_compact.index(
    'firewall_schedule_copy_checked_value(0,date_present,date_value,"1111111",date_buffer,sizeof(date_buffer))',
    lw_date_error)
lw_date_copy_error = lw_schedule_compact.index("if(status!=0)", lw_date_copy)
lw_time_read = lw_schedule_compact.index(
    'firewall_read_string_setting_with_presence("filter_lw_time_x",&time_value,&time_present)',
    lw_date_copy_error)
lw_time_error = lw_schedule_compact.index("if(status!=0)", lw_time_read)
lw_time_copy = lw_schedule_compact.index(
    'firewall_schedule_copy_checked_value(0,time_present,time_value,"00002359",time_buffer,sizeof(time_buffer))',
    lw_time_error)
lw_time_copy_error = lw_schedule_compact.index("if(status!=0)", lw_time_copy)
lw_format = lw_schedule_compact.index(
    "returntimematch_conv_values(mstr,date_buffer,time_buffer);", lw_time_copy_error)
assert (lw_date_read < lw_date_error < lw_date_copy < lw_date_copy_error <
        lw_time_read < lw_time_error < lw_time_copy < lw_time_copy_error < lw_format)
assert "errno=status;return-1;" in lw_schedule_compact

mac_schedule_reader = body(SOURCE, "firewall_read_mac_filter_schedule(char *match, int index)")
mac_schedule_compact = "".join(mac_schedule_reader.split())
mac_date_read = mac_schedule_compact.index(
    'firewall_read_indexed_string_setting_with_presence("macfilter_date_x",index,&date_value,&date_present)')
mac_date_error = mac_schedule_compact.index("if(status!=0)", mac_date_read)
mac_date_copy = mac_schedule_compact.index(
    'firewall_schedule_copy_checked_value(0,date_present,date_value,"1111111",date_buffer,sizeof(date_buffer))',
    mac_date_error)
mac_date_copy_error = mac_schedule_compact.index("if(status!=0)", mac_date_copy)
mac_time_read = mac_schedule_compact.index(
    'firewall_read_indexed_string_setting_with_presence("macfilter_time_x",index,&time_value,&time_present)',
    mac_date_copy_error)
mac_time_error = mac_schedule_compact.index("if(status!=0)", mac_time_read)
mac_time_copy = mac_schedule_compact.index(
    'firewall_schedule_copy_checked_value(0,time_present,time_value,"00002359",time_buffer,sizeof(time_buffer))',
    mac_time_error)
mac_time_copy_error = mac_schedule_compact.index("if(status!=0)", mac_time_copy)
mac_format = mac_schedule_compact.index(
    "returntimematch_conv_values(match,date_buffer,time_buffer);", mac_time_copy_error)
assert (mac_date_read < mac_date_error < mac_date_copy < mac_date_copy_error <
        mac_time_read < mac_time_error < mac_time_copy < mac_time_copy_error < mac_format)
assert "errno=status;return-1;" in mac_schedule_compact
assert "return E2BIG;" in SCHEDULE_POLICY
assert '"11111111"' in SCHEDULE_TEST and '"000023590"' in SCHEDULE_TEST
assert "== E2BIG" in SCHEDULE_TEST

# Invalid Lightweight Filter fields are mode-sensitive. Skipping malformed
# allow-list rows remains restrictive (terminal DROP); skipping malformed
# deny-list rows silently omits DROP rules and must abort staging instead.
lw_filter_builder = body(SOURCE, "include_lw_filter(FILE *fp")
lw_filter_compact = " ".join(lw_filter_builder.split())
assert "firewall_lw_filter_invalid_value_status" in SCHEDULE_POLICY
assert "value_is_safe || allowlist_mode" in SCHEDULE_POLICY
assert "firewall_lw_filter_invalid_value_status(1, 0) == 0" in SCHEDULE_TEST
assert "firewall_lw_filter_invalid_value_status(0, 0) == EINVAL" in SCHEDULE_TEST
assert lw_filter_compact.count(
    "field_status = firewall_lw_filter_invalid_value_status( lw_need_drop, field_is_safe);"
) == 6
assert lw_filter_compact.count("if (!field_is_safe) continue;") == 6
assert lw_filter_compact.count("if (field_status != 0)") == 6
assert lw_filter_compact.count("errno = field_status;") == 6
assert "firewall_lw_protocol_selection_parse(" in lw_filter_builder
assert "test_lw_protocol_selection_accepts_exact_ui_tokens" in Path(
    "trunk/user/rc/src/tests/firewall_filter_policy.c"
).read_text()
for field_check in (
    "field_is_safe = firewall_ip_protocol_number_is_safe(proto);",
    "field_is_safe = firewall_tcp_flags_are_safe(flag);",
    "field_is_safe = firewall_port_range_is_safe(srcport, 1);",
    "field_is_safe = firewall_port_range_is_safe(dstport, 1);",
    "field_is_safe = firewall_icmp_type_is_safe(icmp_ptr);",
):
    assert field_check in lw_filter_builder
for failure in (
    'firewall_lw_filter_read_failure("protocol number", i)',
    'firewall_lw_filter_read_failure("TCP flags", i)',
    'firewall_lw_filter_read_failure("source port", i)',
    'firewall_lw_filter_read_failure("destination port", i)',
    'firewall_lw_filter_read_failure("ICMP type", -1)',
):
    assert failure in lw_filter_builder

# Preserve restrictive allow-list semantics even when an individual row's
# schedule is inactive: count the valid configured MAC row before checking its
# schedule, skip inactive rows, and retain the chain's terminal DROP.
mac_emitter = body(SOURCE, "include_mac_filter(FILE *fp, int mac_filter_mode, int num_entries,")
mac_emitter_compact = "".join(mac_emitter.split())
mac_count = mac_emitter_compact.index("mac_num++;")
mac_schedule_read = mac_emitter_compact.index("schedule_status=firewall_read_mac_filter_schedule(mac_timematch,i);")
mac_schedule_error = mac_emitter_compact.index("if(schedule_status<0)gotofailed;", mac_schedule_read)
mac_schedule_inactive = mac_emitter_compact.index("if(schedule_status==0)continue;", mac_schedule_error)
mac_rule_write = mac_emitter_compact.index("if(fprintf(fp,", mac_schedule_inactive)
mac_allowlist_drop = mac_emitter_compact.index(
    "if(mac_filter_mode!=2&&mac_num>0)fprintf(", mac_rule_write)
assert mac_count < mac_schedule_read < mac_schedule_error < mac_schedule_inactive < mac_rule_write < mac_allowlist_drop

# Both IP families abort staged publication on checked MAC/URL schedule read
# failures. Lightweight Filter applies only after a valid active schedule.
for signature in ("ipt_filter_rules(char *man_if", "ip6t_filter_rules(char *man_if"):
    builder = body(SOURCE, signature)
    compact_builder = "".join(builder.split())
    mac_gate = compact_builder.index("if(include_mac_filter(")
    mac_call = compact_builder.index("include_mac_filter(", mac_gate)
    mac_abort = compact_builder.index("firewall_abort_core_restore_after_staging_failure();", mac_gate)
    mac_remove = compact_builder.index('firewall_remove_rule_file(ipt_file,"Firewallrulefile");', mac_abort)
    mac_return = compact_builder.index("return-1;", mac_remove)
    assert mac_gate < mac_call < mac_abort < mac_remove < mac_return
    url_call = compact_builder.index(
        'url_schedule_status=timematch_conv(timematch,"url_date_x","url_time_x");')
    url_gate = compact_builder.index("if(url_schedule_status<0)", url_call)
    url_abort = compact_builder.index("firewall_abort_core_restore_after_staging_failure();", url_gate)
    url_remove = compact_builder.index('firewall_remove_rule_file(ipt_file,"Firewallrulefile");', url_abort)
    url_return = compact_builder.index("return-1;", url_remove)
    url_active = compact_builder.index("if(url_schedule_status>0)", url_return)
    assert url_call < url_gate < url_abort < url_remove < url_return < url_active

ipv4_filter_builder = body(SOURCE, "ipt_filter_rules(char *man_if")
ipv4_filter_compact = "".join(ipv4_filter_builder.split())
lw_call = ipv4_filter_compact.index("lw_schedule_status=timematch_lw_filter_conv(timematch);")
lw_gate = ipv4_filter_compact.index("if(lw_schedule_status<0)", lw_call)
lw_abort = ipv4_filter_compact.index("firewall_abort_core_restore_after_staging_failure();", lw_gate)
lw_remove = ipv4_filter_compact.index('firewall_remove_rule_file(ipt_file,"Firewallrulefile");', lw_abort)
lw_return = ipv4_filter_compact.index("return-1;", lw_remove)
lw_active = ipv4_filter_compact.index("if(lw_schedule_status>0)", lw_return)
lw_include = ipv4_filter_compact.index("lw_status=include_lw_filter(", lw_active)
assert lw_call < lw_gate < lw_abort < lw_remove < lw_return < lw_active < lw_include

print("Firewall IP NVRAM snapshot, builder transaction and schedule integration contract: PASS")
