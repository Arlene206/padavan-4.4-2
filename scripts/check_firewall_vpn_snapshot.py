from pathlib import Path

ROOT = Path("trunk/user/rc/src")
source = (ROOT / "firewall_ex.c").read_text()
policy = (ROOT / "firewall_vpn_snapshot_policy.h").read_text()
test = (ROOT / "tests/firewall_vpn_snapshot_policy.c").read_text()


def body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for position in range(brace, len(text)):
        if text[position] == "{":
            depth += 1
        elif text[position] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


startup = body(source, "start_firewall_ex_locked(void)")
nat = body(source, "ipt_nat_rules(char *man_if")
filter4 = body(source, "ipt_filter_rules(char *man_if")
ipv6 = body(source, "ip6t_filter_rules(char *man_if")
compact = " ".join(source.split())

assert "struct firewall_vpn_snapshot vpn_snapshot;" in startup
assert "struct firewall_aux_service_snapshot aux_service_snapshot;" in startup
assert "firewall_vpn_snapshot_read(" in startup
assert "firewall_aux_service_snapshot_read(" in startup
snapshot = startup.index("firewall_vpn_snapshot_read(")
aux_snapshot = startup.index("firewall_aux_service_snapshot_read(")
first_mutation = startup.index('set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)')
nat_call = startup.index("ipt_nat_rules(man_if")
filter_call = startup.index("ipt_filter_rules(man_if")
vts_snapshot = startup.index("firewall_vts_entry_snapshot_read(")
assert snapshot < aux_snapshot < vts_snapshot < first_mutation < nat_call < filter_call
assert "&vpn_transaction, is_nat_enabled, &vpn_snapshot" in startup
assert "const struct firewall_vts_entry_snapshot *vts_snapshot" in compact
assert "include_vts_nat(fp, vts_snapshot)" in " ".join(nat.split())
assert "vts_snapshot" in filter4
assert "i_use_man, wan_proto, is_nat_enabled, &remote_listener_snapshot, &vpn_snapshot, &filter_shared_snapshot, &aux_service_snapshot, &vts_entry_snapshot, dmz_ip);" in compact
assert "i_tcp_mss, is_nat_enabled, &remote_listener_snapshot, &vpn_snapshot, &filter_shared_snapshot, &aux_service_snapshot, &vts_entry_snapshot, dmz_ip);" in compact
assert "i_tcp_mss, &remote_listener_snapshot, &vpn_snapshot, &filter_shared_snapshot, &aux_service_snapshot);" in compact

common = (
    "vpns_enable", "vpns_type", "vpns_actl",
    "vpnc_enable", "vpnc_type", "vpnc_sfw",
)
openvpn = (
    "vpns_ov_mode", "vpns_ov_prot", "vpns_ov_port",
    "vpnc_ov_mode", "vpnc_ov_cnat",
)
for name, builder in (("IPv4 NAT", nat), ("IPv4 filter", filter4)):
    for field in common + openvpn:
        assert f"vpn_snapshot->{field}" in builder, (name, field)
    for key in common:
        assert f'firewall_read_integer_setting("{key}"' not in builder, (name, key)
    for key in openvpn:
        assert f'firewall_read_integer_setting("{key}"' not in builder, (name, key)

for field in ("vpns_vuse", "vpns_vnet", "vpnc_ov_prot", "vpnc_ov_port"):
    assert f"vpn_snapshot->{field}" in nat, field

for field in ("vpns_enabled_flag", "vpns_type", "vpns_ov_prot", "vpns_ov_port"):
    assert f"vpn_snapshot->{field}" in ipv6, field
for key in ("vpns_enable", "vpns_type", "vpns_ov_prot", "vpns_ov_port"):
    assert f'firewall_read_enabled_setting("{key}"' not in ipv6, key
    assert f'firewall_read_integer_setting("{key}"' not in ipv6, key
for key in ("vpns_vuse", "vpns_vnet", "vpnc_ov_prot", "vpnc_ov_port"):
    assert f'firewall_read_integer_setting("{key}"' not in nat, key
assert 'firewall_read_string_setting_copy_status(\n\t\t"vpns_vnet"' not in nat

assert "firewall_nvram_int_status(" in policy
assert "firewall_nvram_match_status(" in policy
assert "vpns_enabled_flag" in policy
assert "firewall_nvram_copy_string_status(" in policy
assert "firewall_nvram_ipv4_address_is_valid(candidate.vpns_vnet)" in policy
assert "begin_transaction(context)" in policy
assert "end_transaction(context)" in policy
assert "saved_errno = errno;" in policy
assert "memset(snapshot, 0, sizeof(*snapshot));" in policy

for case in (
    "test_nat_and_filter_share_one_vpn_generation",
    "test_nat_disabled_skips_nat_only_settings",
    "test_ipv6_exact_toggle_semantics_share_integer_read",
    "test_missing_values_keep_defaults_and_bad_pool_is_rejected",
    "test_each_read_failure_closes_and_discards_snapshot",
    "test_begin_end_and_first_error_status",
    "test_invalid_arguments_do_not_begin_transaction",
):
    assert case in test, case

print("Firewall VPN snapshot source contract: PASS")
