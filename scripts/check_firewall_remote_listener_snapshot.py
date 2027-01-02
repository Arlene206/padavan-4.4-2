from pathlib import Path

ROOT = Path("trunk/user/rc/src")
source = (ROOT / "firewall_ex.c").read_text()
policy = (ROOT / "firewall_remote_listener_snapshot_policy.h").read_text()
aux_policy = (ROOT / "firewall_aux_service_snapshot_policy.h").read_text()
vts_policy = (ROOT / "firewall_vts_entry_snapshot_policy.h").read_text()
vts_test = (ROOT / "tests/firewall_vts_entry_snapshot_policy.c").read_text()
test = (ROOT / "tests/firewall_remote_listener_snapshot_policy.c").read_text()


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
filter6 = body(source, "ip6t_filter_rules(char *man_if")
compact = " ".join(source.split())

assert "struct firewall_remote_listener_snapshot remote_listener_snapshot;" in startup
assert "firewall_remote_listener_snapshot_read(" in startup
snapshot = startup.index("firewall_remote_listener_snapshot_read(")
aux_snapshot = startup.index("firewall_aux_service_snapshot_read(")
rp_filter = startup.index('set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)')
nat_call = startup.index("ipt_nat_rules(man_if")
filter4_call = startup.index("ipt_filter_rules(man_if")
filter6_call = startup.index("ip6t_filter_rules(man_if")
vts_snapshot = startup.index("firewall_vts_entry_snapshot_read(")
assert snapshot < aux_snapshot < vts_snapshot < rp_filter < nat_call < filter4_call < filter6_call
assert "is_udpxy_disabled = !remote_listener_snapshot.udpxy_enabled;" in startup
assert 'firewall_read_match_setting("udpxy_enable_x", "0"' not in startup
assert "is_auxiliary_services_enabled" in startup
assert "remote_listener_snapshot.firewall_enabled" in startup
assert "firewall_ipv4_address_is_safe(dmz_ip)" in startup

assert "int use_man, int wan_proto, int is_nat_enabled, const struct firewall_remote_listener_snapshot *remote_snapshot, const struct firewall_vpn_snapshot *vpn_snapshot, const struct firewall_filter_shared_snapshot *shared_snapshot, const struct firewall_aux_service_snapshot *aux_snapshot, const struct firewall_vts_entry_snapshot *vts_snapshot, const char *dmz_ip)" in compact
assert "int tcp_mss_need, int is_nat_enabled, const struct firewall_remote_listener_snapshot *remote_snapshot, const struct firewall_vpn_snapshot *vpn_snapshot, const struct firewall_filter_shared_snapshot *shared_snapshot, const struct firewall_aux_service_snapshot *aux_snapshot, const struct firewall_vts_entry_snapshot *vts_snapshot, const char *dmz_ip)" in compact
assert "i_use_man, wan_proto, is_nat_enabled, &remote_listener_snapshot, &vpn_snapshot, &filter_shared_snapshot, &aux_service_snapshot, &vts_entry_snapshot, dmz_ip);" in compact
assert "i_tcp_mss, is_nat_enabled, &remote_listener_snapshot, &vpn_snapshot, &filter_shared_snapshot, &aux_service_snapshot, &vts_entry_snapshot, dmz_ip);" in compact
assert "char *logaccept, char *logdrop, int tcp_mss_need, const struct firewall_remote_listener_snapshot *remote_snapshot, const struct firewall_vpn_snapshot *vpn_snapshot, const struct firewall_filter_shared_snapshot *shared_snapshot, const struct firewall_aux_service_snapshot *aux_snapshot)" in compact
assert "i_tcp_mss, &remote_listener_snapshot, &vpn_snapshot, &filter_shared_snapshot, &aux_service_snapshot);" in compact

shared_fields = (
    "firewall_enabled", "http_proto", "misc_http_enabled", "misc_http_port",
    "http_lan_port", "https_wopen", "https_wport", "https_lport",
    "sshd_enabled", "sshd_wopen", "sshd_wport", "ftpd_enabled",
    "ftpd_wopen", "ftpd_wport", "udpxy_enabled", "udpxy_wopen",
    "udpxy_port", "udpxy_wport",
)
remote_keys = (
    "fw_enable_x", "http_proto", "misc_http_x", "misc_httpport_x",
    "http_lanport", "https_wopen", "https_wport", "https_lport",
    "sshd_enable", "sshd_wopen", "sshd_wport", "enable_ftp",
    "ftpd_wopen", "ftpd_wport", "udpxy_enable_x", "udpxy_wopen",
    "udpxy_wport",
)
for name, builder in (
    ("IPv4 NAT", nat),
    ("IPv4 filter", filter4),
    ("IPv6 filter", filter6),
):
    for field in shared_fields:
        if field == "udpxy_enabled" and name != "IPv4 filter":
            continue
        assert f"remote_snapshot->{field}" in builder, (name, field)
    for key in remote_keys:
        for reader in (
            "firewall_read_enabled_setting",
            "firewall_read_not_zero_setting",
            "firewall_read_integer_setting",
        ):
            assert f'{reader}("{key}"' not in builder, (name, reader, key)

aux_fields = (
    "is_trmd_supported = aux_snapshot->trmd_supported;",
    "is_trmd_enabled = aux_snapshot->trmd_enabled;",
    "is_trmd_ropen = aux_snapshot->trmd_remote_open;",
    "i_trmd_pport = aux_snapshot->trmd_port;",
    "i_trmd_rport = aux_snapshot->trmd_remote_port;",
    "is_aria_supported = aux_snapshot->aria_supported;",
    "is_aria_enabled = aux_snapshot->aria_enabled;",
    "is_aria_ropen = aux_snapshot->aria_remote_open;",
    "i_aria_pport = aux_snapshot->aria_port;",
    "i_aria_rport = aux_snapshot->aria_remote_port",
)
for name, builder in (("IPv4 NAT", nat), ("IPv4 filter", filter4), ("IPv6 filter", filter6)):
    for field in aux_fields:
        assert field in builder, (name, field)
    for key in ("trmd_enable", "trmd_ropen", "aria_enable", "aria_ropen"):
        assert f'firewall_read_enabled_setting("{key}"' not in builder, (name, key)
    for key in ("trmd_pport", "trmd_rport", "aria_pport", "aria_rport"):
        assert f'firewall_read_integer_setting("{key}"' not in builder, (name, key)
    assert "is_torrent_support()" not in builder, name
    assert "is_aria_support()" not in builder, name

for name, builder in (("IPv4 filter", filter4), ("IPv6 filter", filter6)):
    app_field = builder.index("is_trmd_supported = aux_snapshot->trmd_supported;")
    app_gate = builder.rfind("if (is_fw_enabled) {", 0, app_field)
    aria_field = builder.index("i_aria_rport = aux_snapshot->aria_remote_port;", app_field)
    gate_end = builder.find("\n\t}", aria_field)
    assert 0 <= app_gate < app_field < aria_field < gate_end, name

for name, builder in (("IPv4 NAT", nat), ("IPv4 filter", filter4)):
    for field in (
        "is_battlenet_enabled = aux_snapshot->battlenet_enabled;",
        "is_vts_enabled = aux_snapshot->vts_enabled;",
    ):
        assert field in builder, (name, field)

assert "include_vts_nat(fp, vts_snapshot)" in " ".join(nat.split())
assert "vts_snapshot" in filter4
assert "vts_status = include_vts_nat(fp, vts_snapshot);" in nat
assert "vts_status = include_vts_filter(fp, lan_ip, logaccept," in filter4
assert "vts_snapshot" in filter4
assert "firewall_vts_entry_snapshot_read(" in startup
assert "vts_snapshot, dmz_ip" not in startup

assert "firewall_aux_service_snapshot_read(" in aux_policy
assert "firewall_vts_entry_count_is_safe" in aux_policy
assert "firewall_remote_listener_read_enabled(" in vts_policy
assert "firewall_remote_listener_read_integer(" in vts_policy
assert "actual_count != entry_count" in vts_policy
assert "actual_enabled != expected_enabled" in vts_policy
assert "test_rows_and_count_share_one_nvram_generation" in vts_test
assert "test_enable_and_count_must_match_the_row_generation" in vts_test
assert "test_disabled_nat_skips_optional_vts_reads" in vts_test
assert "firewall_remote_listener_read_status" in policy
assert "firewall_remote_listener_write_status" in policy
assert "firewall_remote_listener_read_sshd_enabled(" in policy
sshd_mode_reader = body(policy, "firewall_remote_listener_read_sshd_enabled(")
assert "mode < 0 || mode > 2" in sshd_mode_reader
assert "isspace((unsigned char)*cursor)" in sshd_mode_reader
assert 'firewall_remote_listener_read_not_zero(\n            get_value, context, "sshd_enable"' not in policy
assert "end_transaction(context)" in policy
assert "memset(snapshot, 0, sizeof(*snapshot));" in policy
for case in (
    "test_all_listener_rules_share_one_generation",
    "test_disabled_firewall_keeps_legacy_missing_defaults",
    "test_empty_sshd_mode_disables_listener",
    "test_invalid_sshd_mode_fails_closed",
    "test_open_ssh_backend_modes_remain_enabled",
    "test_read_failures_close_transaction_and_clear_snapshot",
    "test_begin_and_end_failures_do_not_publish",
    "test_first_read_error_survives_close_error",
    "test_invalid_arguments_do_not_open_transaction",
):
    assert case in test, case

print("Firewall remote-listener snapshot source contract: PASS")
