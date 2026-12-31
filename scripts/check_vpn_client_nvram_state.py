#!/usr/bin/env python3
"""Source contract for VPN client runtime NVRAM/DNS error handling."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def body(source, signature):
    search_from = 0
    while True:
        start = source.find(signature, search_from)
        assert start >= 0, "missing function: " + signature
        opening = source.find("{", start + len(signature))
        terminator = source.find(";", start + len(signature))
        if opening >= 0 and (terminator < 0 or opening < terminator):
            break
        if terminator < 0:
            raise AssertionError("missing body: " + signature)
        # Skip a forward declaration and resolve the later function definition.
        search_from = terminator + 1
    depth = 0
    state = "code"
    position = opening
    while position < len(source):
        ch = source[position]
        nxt = source[position + 1] if position + 1 < len(source) else ""
        if state == "code":
            if ch == "/" and nxt == "*":
                state = "comment"
                position += 2
                continue
            if ch == "/" and nxt == "/":
                state = "line"
                position += 2
                continue
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:position]
        elif state == "comment":
            if ch == "*" and nxt == "/":
                state = "code"
                position += 2
                continue
        elif state == "line":
            if ch == "\n":
                state = "code"
        elif state in ("string", "char"):
            if ch == "\\":
                position += 2
                continue
            if (state == "string" and ch == '"') or (state == "char" and ch == "'"):
                state = "code"
        position += 1
    raise AssertionError("unterminated function: " + signature)


def ordered(source, tokens, label):
    position = -1
    for token in tokens:
        found = source.find(token, position + 1)
        assert found >= 0, label + ": missing/out of order " + repr(token)
        position = found


vpn = (ROOT / "trunk/user/rc/src/vpn_client.c").read_text()
header = (ROOT / "trunk/user/rc/src/vpn_client_nvram_policy.h").read_text()
route_policy = (ROOT / "trunk/user/rc/src/vpn_client_route_lease_policy.h").read_text()
route_file = (ROOT / "trunk/user/rc/src/vpn_client_route_lease_file.h").read_text()
route_policy_test = (ROOT / "trunk/user/rc/src/tests/vpn_client_route_lease_policy.c").read_text()
route_file_test = (ROOT / "trunk/user/rc/src/tests/vpn_client_route_lease_file.c").read_text()
assert "api_result == 0 && !value_present" in header
assert "api_result == 1 && value_present" in header
ppp_policy = (ROOT / "trunk/user/rc/src/ppp_option_value_policy.h").read_text()
ppp_test = (ROOT / "trunk/user/rc/src/tests/ppp_option_value_policy.c").read_text()
pppd_start_policy = (ROOT / "trunk/user/rc/src/vpn_client_pppd_start_policy.h").read_text()
pppd_start_test = (ROOT / "trunk/user/rc/src/tests/vpn_client_pppd_start_policy.c").read_text()
test = (ROOT / "trunk/user/rc/src/tests/vpn_client_nvram_policy.c").read_text()
vpn_callback_policy = (ROOT / "trunk/user/rc/src/vpn_client_callback_policy.h").read_text()
vpn_callback_test = (ROOT / "trunk/user/rc/src/tests/vpn_client_callback_policy.c").read_text()
rc_header = (ROOT / "trunk/user/rc/src/rc.h").read_text()
openvpn = (ROOT / "trunk/user/rc/src/vpn_openvpn.c").read_text()

assert '#include "vpn_client_nvram_policy.h"' in vpn
assert '#include "vpn_client_route_lease_file.h"' in vpn
assert "O_NOFOLLOW" in route_file and "openvpn_config_file_publish" in route_file
assert "test_refuse_symlink_and_non_private_state" in route_file_test
assert "test_refuse_hardlinked_and_malformed_state" in route_file_test
assert "(st.st_mode & 07777) != S_IRWXU" in route_file
assert "test_route_lease_directory_is_owner_only" in route_file_test
assert "test_missing_parent_directory_is_absent_lease" in route_file_test
assert '#include "rc_io_retry_policy.h"' in route_file
assert "rc_io_retry_on_eintr(errno, interruptions)" in route_file
assert "vpn_client_route_lease_file_read_with_ops" in route_file
assert "test_route_lease_file_read_bounds_eintr_retries" in route_file_test
assert "test_route_lease_apply_replays_exact_route_intents" in route_policy_test
assert "int restore_dns_from_vpnc(void);" in rc_header
assert "void restore_dns_from_vpnc(void);" not in rc_header

start = body(vpn, "static int\nstart_vpn_client_locked(void)")
assert "vpn_client_read_start_config_snapshot(&config)" in start
assert "vpn_client_clear_runtime_state_status()" in start
assert "config.peer_line" in start and "config.user_line" in start
assert "config.pass_line" in start and "config.pppd_options" in start
assert "nvram_safe_get(" not in start
assert "nvram_get_int(" not in start
assert "nvram_match(" not in start
assert "nvram_invmatch(" not in start
assert "safe_pppd_line(" not in start
file_open = start.index("fp = ppp_options_file_open(vpnc_opt);")
assert start.index("vpn_client_read_start_config_snapshot(&config)") < file_open
for token in (
    "config.peer_line",
    "config.user_line",
    "config.pass_line",
    "config.pppd_options",
):
    assert start.find(token, file_open) >= file_open, token
assert "free(config.pppd_options);" in start
assert "pptp_server" in start
assert "vpn_client_pppd_start_policy_prepare_route_lease" in pppd_start_policy
assert "test_route_lease_preflight_only_replays_for_absent_session" in pppd_start_test
assert "firmware_update_vpn_client_presence(&l2tp_scan_error)" in start
assert "VPN client process is already running; leaving its route lease and configuration untouched" in start
assert "cannot verify VPN client process ownership; refusing startup" in start
assert "refusing VPN client startup while previous route lease cleanup is pending" in start
assert "test_route_lease_preflight_combines_all_ppp_owners" in pppd_start_test
assert "test_cross_protocol_preflight_preserves_running_openvpn_owner" in pppd_start_test
ordered(start, [
    "vpn_client_read_start_config_snapshot(&config)",
    "i_type = config.type",
    "openvpn_owner_state = firmware_update_openvpn_client_presence(",
    "vpn_client_pppd_start_identity(",
    "firmware_update_vpn_client_presence(&l2tp_scan_error)",
    "vpn_client_pppd_start_policy_combine_presence_with_openvpn(",
    "vpn_client_pppd_start_policy_prepare_route_lease(",
    "vpn_client_pppd_start_replay_route_lease",
    "if (!config.enabled)",
    "if (i_type == 2)",
    "openvpn_start_status = start_openvpn_client();",
    "vpn_client_openvpn_start_status_normalize(",
    "vpn_client_clear_runtime_state_status()",
], "every VPN protocol must replay saved routes after both PPP owners are confirmed absent")

snapshot = body(vpn, "static int\nvpn_client_read_start_config_snapshot(")
ordered(snapshot, [
    "nvram_transaction_begin(&transaction)",
    '"vpnc_enable"',
    '"vpnc_type"',
    '"vpnc_auth"',
    '"vpnc_mppe"',
    '"vpnc_mtu"',
    '"vpnc_mru"',
    '"vpnc_dgw"',
    '"vpnc_peer"',
    '"vpnc_user"',
    '"vpnc_pass"',
    '"vpnc_pppd"',
    "nvram_transaction_end(&transaction)",
    "*config = pending;",
], "VPN PPP startup transaction")
assert "vpn_client_nvram_copy_status(" in vpn
assert "vpn_client_nvram_copy_status(" in header
assert "vpn_client_nvram_read_clamped_int_status(" in header
assert "vpn_client_nvram_copy_status" in test
assert "vpn_client_nvram_read_clamped_int_status" in test
clear_runtime = body(vpn, "int\nvpn_client_clear_runtime_state_status(")
assert "vpn_client_nvram_clear_runtime_state(" in clear_runtime

setter = body(vpn, "int\nvpn_client_nvram_set_temp_status(")
ordered(setter, [
    "api_result = nvram_set_temp(name, value);",
    "saved_errno = errno;",
    "status = vpn_client_nvram_write_status(api_result, saved_errno);"
], "checked VPN NVRAM setter")
restore = body(vpn, "int\nrestore_dns_from_vpnc(void)")
ordered(restore, [
    "api_result = nvram_get_checked(\"vpnc_dns_t\", &vpnc_dns);",
    "status = vpn_client_nvram_read_status(",
    "snapshot_read_status = status;",
    "if (snapshot_read_status != 0)",
    "if (api_result == 1 && vpnc_dns[0] != '\\0')",
    "snapshot_clear_status = vpn_client_nvram_set_temp_status(",
    "if (snapshot_clear_status != 0)",
    "if (vpn_client_dns_restore_refresh_required(",
    "refresh_status = refresh_resolvconf_nonfatal(",
    "\"VPN client DNS restoration\", 0);",
    "domain_status = vpn_client_nvram_clear_domain_snapshot(",
    "status = route_status_accumulate(status, domain_status);",
    "return status;"
], "VPN DNS cleanup")
assert "snapshot_clear_status = 0" in restore
assert "vpn_client_dns_restore_refresh_required" in vpn
assert "refresh_resolvconf_nonfatal(\"VPN client DNS removal\", 0);" not in restore
assert "refresh_status = refresh_resolvconf_nonfatal(" in restore
assert "status = route_status_accumulate(status, refresh_status);" in restore
assert "vpn_client_dns_restore_refresh_required" in header
assert "test_dns_restore_retries_resolver_rebuild_after_marker_clear" in test
assert "nvram_safe_get(\"vpnc_dns_t\")" not in restore
l2tp_start = start.index('vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "l2tp_cli_t", "1")')
l2tp_gate = start.index("if (saved_errno != 0)", l2tp_start)
l2tp_daemon = start.index("xl2tpd_status = safe_start_xl2tpd_locked()", l2tp_gate)
assert l2tp_start < l2tp_gate < l2tp_daemon
stop = body(vpn, "static int\nstop_vpn_client_locked(void)")
ordered(stop, [
    "stop_status = stop_vpn_client_ppp(0)",
    "route_cleanup_status = vpn_client_route_lease_replay_saved();",
    "route_status = restore_dns_from_vpnc();",
    "if (route_cleanup_status == 0) {",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "l2tp_cli_t", "0")',
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_state_t", "0")',
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNC_PPP_UP_SCRIPT)',
    'ppp_callback_link_remove_from_directory(\n\t\t    "/tmp/ppp", "/sbin/rc", VPNC_PPP_DW_SCRIPT)',
    "return cleanup_status;"
], "VPN stop retries saved route lease before marker clear")
assert "nvram_set_int_temp(" not in vpn

restart = body(vpn, "static int\nrestart_vpn_client_locked(void)")
assert "restore_dns_from_vpnc()" not in restart
ordered(restart, [
    "stop_status = stop_vpn_client_locked();",
    "xl2tpd_start_policy_wait_full_delay(1, sleep);",
    "start_status = start_vpn_client_locked();",
    "firewall_status = restart_firewall();"
], "VPN restart reuses stop-owned resolver cleanup")

ipup = body(vpn, "ipup_vpnc_main(int argc, char **argv)")
ordered(ipup, [
    "vpn_client_route_lease_replay_saved()",
    "vpn_client_route_lease_build_record(ifname, gw, &route_lease)",
    "vpn_client_route_lease_publish_record_ex(",
    "if (!route_lease_published)",
    "vpn_client_route_lease_apply_record(&route_lease, 1)",
    'vpn_client_nvram_set_temp_status(\n\t\tNULL, "vpnc_state_t", "1")',
    "errno = 0;",
    'api_result = nvram_get_checked("vpnc_pdns", &pdns_value);',
    "read_errno = errno;",
    "pdns_status = vpn_client_nvram_read_dns_policy_status(",
    "if (pdns_status != 0)",
    "if (pdns_status == 0) {",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_dns_t", buf)',
    "if (route_status == 0) {",
    "refresh_status = refresh_resolvconf_nonfatal(",
    '"VPN client DNS update", 0);',
    "status = route_status_accumulate(status, refresh_status);",
    "if (refresh_status != 0)",
    '"VPN client DNS resolver reconciliation failed (status=%d)"',
    "check_if_file_exist_status(script_name, &script_exists)",
    "vpn_client_callback_optional_script_status(",
    "else if (run_script)"
], "VPN up persists route lease before route side effects")
assert 'nvram_get_int("vpnc_pdns")' not in ipup
assert "preserving existing resolver state" in ipup
assert 'if (strlen(buf) > 0)' not in ipup
assert "check_if_file_exist_status(script_name, &script_exists)" in ipup
assert "vpn_client_callback_optional_script_status(" in ipup
assert "else if (run_script)" in ipup
assert "if (check_if_file_exist(script_name))" not in ipup
assert "test_optional_script_presence_preserves_inspection_errors" in vpn_callback_test
assert "inspection_status > 0 ? inspection_status : EIO" in vpn_callback_policy

restore = body(vpn, "int\nrestore_dns_from_vpnc(void)")
ordered(restore, [
    "snapshot_read_status = status;",
    "if (snapshot_read_status != 0)",
    "if (vpn_client_dns_restore_refresh_required(",
    "status = route_status_accumulate(status, refresh_status);",
    "domain_status = vpn_client_nvram_clear_domain_snapshot(",
    "status = route_status_accumulate(status, domain_status);",
    "if (status != 0)",
    "errno = status;",
    "return status;"
], "VPN DNS/domain snapshot cleanup")
assert "vpn_client_nvram_clear_domain_snapshot" in header
assert "vpn_client_nvram_clear_domain_snapshot" in header

route_build = body(vpn, "static int\nvpn_client_route_lease_build_record(")
ordered(route_build, [
    "vpn_client_callback_interface_is_valid(ifname)",
    "vpn_client_route_lease_ipv4_valid(gateway)",
    'fields[0].name = "vpnc_dgw"',
    'fields[1].name = "vpnc_rnet"',
    'fields[2].name = "vpnc_rmsk"',
    'fields[3].name = "lan_ipaddr"',
    'fields[4].name = "lan_netmask"',
    "vpn_client_nvram_copy_snapshot(",
    "vpn_client_route_lease_default_route_config_status(",
    "record->default_route = default_route ? 1U : 0U",
    "vpn_client_route_lease_remote_config_status(",
    "if (!remote_configured)",
    "vpn_client_route_lease_lan_config_status(",
    "is_same_subnet2",
    "record->remote_route = 1U"
], "VPN route lease must use one checked NVRAM settings generation")
assert "nvram_get_checked(" not in route_build
assert "nvram_safe_get(" not in route_build
assert "vpn_client_read_match_setting_checked" not in vpn
assert "vpn_client_read_string_setting_checked" not in vpn
route_nvram_begin = body(vpn, "static int\nvpn_client_route_nvram_begin(")
route_nvram_get = body(vpn, "static int\nvpn_client_route_nvram_get(")
route_nvram_end = body(vpn, "static int\nvpn_client_route_nvram_end(")
assert "nvram_transaction_begin(" in route_nvram_begin
assert "nvram_transaction_get(" in route_nvram_get
assert "nvram_transaction_end(" in route_nvram_end
assert "vpn_client_nvram_copy_snapshot" in header
assert "vpn_client_route_lease_lan_config_status" in route_policy
assert (
    "vpn_client_route_lease_ipv4_netmask_valid(netmask)" in
    body(route_policy, "vpn_client_route_lease_lan_config_status(")
)
assert "test_lan_route_snapshot_requires_a_contiguous_local_netmask" in route_policy_test
assert "vpn_client_route_lease_record_valid" in route_policy
assert "route_status_idempotent_delete" in route_policy
assert "VPN_CLIENT_ROUTE_LEASE_FILE" in route_policy
replay = body(vpn, "static int\nvpn_client_route_lease_replay_saved(void)")
ordered(replay, [
    "vpn_client_route_lease_file_read(",
    "if (!present)",
    "vpn_client_route_lease_apply_record(&record, 0)",
    "vpn_client_route_lease_file_remove("
], "VPN stop-owner exact lease replay")

ipdown = body(vpn, "ipdown_vpnc_main(int argc, char **argv)")
ordered(ipdown, [
    "vpn_client_route_lease_file_read(",
    "if (route_cleanup_status == 0 && !route_lease_present)",
    "vpn_client_route_lease_build_record(",
    "vpn_client_route_lease_publish_record_ex(",
    "if (route_lease_publish_status != 0 && !route_lease_published)",
    "route_lease_present = 1;",
    "if (route_cleanup_status == 0 && route_lease_present)",
    "vpn_client_route_lease_apply_record(",
    "vpn_client_route_lease_file_remove(",
    "if (route_cleanup_status == 0) {",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_state_t", "0")',
    "route_status = restore_dns_from_vpnc();",
    "check_if_file_exist_status(script_name, &script_exists)",
    "vpn_client_callback_optional_script_status(",
    "else if (run_script)"
], "VPN down retains even an empty route-intent journal until validated teardown succeeds")
assert "route_lease_present = 1;" in ipdown
assert "vpn_client_route_lease_has_routes(&route_lease)" not in ipdown
assert "check_if_file_exist_status(script_name, &script_exists)" in ipdown
assert "vpn_client_callback_optional_script_status(" in ipdown
assert "else if (run_script)" in ipdown
assert "if (check_if_file_exist(script_name))" not in ipdown

for token in (
    "test_cache_backed_text_is_copied_without_truncation",
    "test_write_status_preserves_errno",
    "test_read_status_distinguishes_absence_from_failure",
    "test_match_status_preserves_exact_match_and_missing_defaults",
    "test_boolean_read_status_preserves_legacy_defaults_and_rejects_invalid_values",
    "test_runtime_clear_publishes_dns_domain_and_state_in_order",
    "test_runtime_clear_stops_at_first_failed_write",
    "test_domain_snapshot_clear_publishes_empty_value_and_reports_failure",
    "test_invalid_sequence_does_not_write",
    "test_snapshot_copies_one_locked_generation_before_cache_reuse",
    "test_snapshot_missing_keys_keep_empty_default",
    "test_snapshot_read_failure_closes_and_invalidates_complete_tuple",
    "test_snapshot_begin_and_close_failures_are_reported_and_invalidated",
    "test_snapshot_rejects_invalid_fields_before_locking",
):
    assert token in test and token + "();" in test
assert "test_multiline_allocator_preserves_format_and_blocks_ipparam" in ppp_test
assert "ppp_option_text_escape_alloc" in ppp_policy and "ppp_option_text_escape_alloc" in ppp_test
for token in (
    "vpn_client_nvram_write_status",
    "vpn_client_nvram_read_status",
    "vpn_client_nvram_match_status",
    "vpn_client_nvram_read_bool_status",
    "vpn_client_nvram_clear_runtime_state",
    "vpn_client_nvram_copy_text",
):
    assert token in header

openvpn_up = body(openvpn, "static int\non_client_ifup(void)")
openvpn_down = body(openvpn, "static int\non_client_ifdown(void)")
client_snapshot = body(openvpn, "static int\nopenvpn_read_client_config_snapshot(")
ordered(client_snapshot, [
    '"vpnc_enable"',
    '"vpnc_type"',
    '"vpnc_ov_mode"',
    'openvpn_server_acl_copy_text(&transaction, "vpnc_peer"',
    'openvpn_server_acl_copy_text(&transaction, "vpnc_user"',
    'openvpn_server_acl_copy_text(&transaction, "vpnc_pass"',
    "nvram_transaction_end(&transaction)",
    "*config = pending;",
], "OpenVPN client snapshot and credentials")
secret = body(openvpn, "static int\nopenvpn_create_client_secret(")
secret_compact = "".join(secret.split())
assert "openvpn_client_secret_publish_ex(secret_file,username,password,cleanup,published)" in secret_compact
assert 'nvram_safe_get("vpnc_user")' not in secret
assert 'nvram_safe_get("vpnc_pass")' not in secret
client_conf = body(openvpn, "static int\nopenvpn_create_client_conf(")
assert 'openvpn_create_client_secret("secret", config->username,' in client_conf
client_conf_compact = "".join(client_conf.split())
assert ('openvpn_create_client_secret("secret",config->username,'
        'config->password,&secret_cleanup,secret_published_out)!=0') in client_conf_compact
assert "openvpn_client_secret_cleanup_staged(&secret_cleanup)" in client_conf
openvpn_start = body(openvpn, "int\nstart_openvpn_client(void)")
ordered(openvpn_start, [
    "openvpn_read_client_config_snapshot(&config)",
    "vpn_client_clear_runtime_state_status()",
    "openvpn_create_client_conf(vpnc_cfg, &config,",
    "_eval(openvpn_argv, NULL, 0, NULL)",
], "OpenVPN snapshot before runtime-state mutation")

openvpn_entry = body(openvpn, "int\novpn_client_script_main(int argc, char **argv)")
openvpn_up_compact = " ".join(openvpn_up.split())
assert 'api_result = nvram_get_checked("vpnc_pdns", &pdns_value);' in openvpn_up
assert "pdns_status = vpn_client_nvram_read_dns_policy_status(" in openvpn_up
assert 'nvram_get_int("vpnc_pdns")' not in openvpn_up
ordered(openvpn_up, [
    'api_result = nvram_get_checked("vpnc_pdns", &pdns_value);',
    "read_errno = errno;",
    "pdns_status = vpn_client_nvram_read_dns_policy_status(",
    "if (pdns_status != 0)",
    "status = route_status_accumulate(status, pdns_status);",
    "for (i = 0; i < ENV_SCAN_MAX; i++)",
    "if (pdns_status == 0) {",
    'values[value_count].name = "vpnc_dom_t";',
    'values[value_count].name = "vpnc_state_t";',
    "vpn_client_nvram_set_all_values(",
    'vpn_client_nvram_set_temp_status(\n\t\t\tNULL, "vpnc_state_t", "1")',
    'vpn_client_nvram_set_temp_status(NULL, "vpnc_dns_t", buf)',
    'call_client_script(VPN_CLIENT_UPDOWN_SCRIPT, "up");',
    "return status;"
], "OpenVPN client up checked DNS policy and mandatory state/hook")
assert "preserving existing resolver state" in openvpn_up
assert "vpn_server_config_int_status" not in openvpn_up
assert "pdns_value, 0, 0, 1," not in openvpn_up
assert openvpn_up.count("vpn_client_nvram_read_dns_policy_status(") == 1
assert "vpn_client_nvram_read_bool_status(" not in openvpn_up
assert "vpn_client_nvram_read_dns_policy_status(" in ipup
assert "vpn_client_nvram_read_bool_status(" not in ipup
for token in (
    "VPN_CLIENT_DNS_POLICY_DISABLED = 0",
    "VPN_CLIENT_DNS_POLICY_ADD_TO_CURRENT = 1",
    "VPN_CLIENT_DNS_POLICY_REPLACE_CURRENT = 2",
    "vpn_client_nvram_read_dns_policy_status(",
):
    assert token in header
assert "test_dns_policy_read_status_accepts_all_ui_modes" in test
assert "if (pdns_status == 0 && vpnc_pdns > 0)" in openvpn_up
ordered(openvpn_down, [
    'vpn_client_nvram_set_temp_status(NULL, "vpnc_state_t", "0")',
    "dns_status = restore_dns_from_vpnc();",
    "status = route_status_accumulate(status, dns_status);",
    'call_client_script(VPN_CLIENT_UPDOWN_SCRIPT, "down");',
    "return status;"
], "OpenVPN client down NVRAM status")
assert "return on_client_ifup();" in openvpn_entry
assert "return on_client_ifdown();" in openvpn_entry
assert "nvram_set_int_temp(" not in openvpn_up + openvpn_down
assert "nvram_set_temp(" not in openvpn_up + openvpn_down
assert "int vpn_client_nvram_set_temp_status(void *context" in rc_header
assert "vpn_client_nvram_set_all_values" in header
print("VPN client runtime NVRAM/DNS fail-closed source contract: PASS")
