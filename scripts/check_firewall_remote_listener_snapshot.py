from pathlib import Path

ROOT = Path("trunk/user/rc/src")
source = (ROOT / "firewall_ex.c").read_text()
policy = (ROOT / "firewall_remote_listener_snapshot_policy.h").read_text()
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
compact = " ".join(source.split())

assert "struct firewall_remote_listener_snapshot remote_listener_snapshot;" in startup
assert "firewall_remote_listener_snapshot_read(" in startup
snapshot = startup.index("firewall_remote_listener_snapshot_read(")
rp_filter = startup.index('set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)')
nat_call = startup.index("ipt_nat_rules(man_if")
filter_call = startup.index("ipt_filter_rules(man_if")
assert snapshot < rp_filter < nat_call < filter_call
assert "is_udpxy_disabled = !remote_listener_snapshot.udpxy_enabled;" in startup
assert 'firewall_read_match_setting("udpxy_enable_x", "0"' not in startup
assert "i_use_man, wan_proto, is_nat_enabled, &remote_listener_snapshot, dmz_ip);" in compact
assert "i_tcp_mss, is_nat_enabled, &remote_listener_snapshot, dmz_ip);" in compact

shared_fields = (
    "firewall_enabled", "http_proto", "misc_http_enabled", "misc_http_port",
    "http_lan_port", "https_wopen", "https_wport", "https_lport",
    "sshd_enabled", "sshd_wopen", "sshd_wport", "ftpd_enabled",
    "ftpd_wopen", "ftpd_wport", "udpxy_enabled", "udpxy_wopen",
    "udpxy_port", "udpxy_wport",
)
for builder_name, builder in (("IPv4 NAT", nat), ("IPv4 filter", filter4)):
    assert "remote_snapshot->firewall_enabled" in builder, builder_name
    for field in shared_fields:
        if builder_name == "IPv4 NAT" and field == "udpxy_enabled":
            continue
        assert f"remote_snapshot->{field}" in builder, (builder_name, field)
    assert 'firewall_read_enabled_setting("fw_enable_x"' not in builder
    for key in (
        "http_proto", "misc_http_x", "misc_httpport_x", "http_lanport",
        "https_wopen", "https_wport", "https_lport", "sshd_enable",
        "sshd_wopen", "sshd_wport", "enable_ftp", "ftpd_wopen",
        "ftpd_wport", "udpxy_enable_x", "udpxy_wopen", "udpxy_wport",
    ):
        for reader in (
            "firewall_read_enabled_setting", "firewall_read_not_zero_setting",
            "firewall_read_integer_setting",
        ):
            assert f'{reader}("{key}"' not in builder, (builder_name, reader, key)

assert "firewall_remote_listener_read_status" in policy
assert "firewall_remote_listener_write_status" in policy
assert "end_transaction(context)" in policy
assert "memset(snapshot, 0, sizeof(*snapshot));" in policy
for case in (
    "test_all_listener_rules_share_one_generation",
    "test_disabled_firewall_keeps_legacy_missing_defaults",
    "test_read_failures_close_transaction_and_clear_snapshot",
    "test_begin_and_end_failures_do_not_publish",
    "test_first_read_error_survives_close_error",
    "test_invalid_arguments_do_not_open_transaction",
):
    assert case in test, case

print("Firewall remote-listener snapshot source contract: PASS")
