#!/usr/bin/env python3
"""Pin checked DHCP integer snapshots before DNSMasq mutates generated files."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SERVICES = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
BOOT_SERVICES = (ROOT / "trunk/user/rc/src/services.c").read_text()
RC_BOOT = (ROOT / "trunk/user/rc/src/rc.c").read_text()
POLICY = (ROOT / "trunk/user/rc/src/dnsmasq_nvram_option_policy.h").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/dnsmasq_nvram_option_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/dnsmasq-lifecycle.yml").read_text()
STATIC_HOST_NVRAM_POLICY = (ROOT / "trunk/user/rc/src/dnsmasq_static_host_nvram_policy.h").read_text()
STATIC_HOST_NVRAM_TEST = (ROOT / "trunk/user/rc/src/tests/dnsmasq_static_host_nvram_policy.c").read_text()
STATIC_HOST_POLICY = (ROOT / "trunk/user/rc/src/dnsmasq_static_host_policy.h").read_text()
STATIC_HOST_TEST = (ROOT / "trunk/user/rc/src/tests/dnsmasq_static_host_policy.c").read_text()



def function_body(source, signature):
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
    raise AssertionError("unterminated function: " + signature)


# These wrappers became redundant when all generated DHCP integer
# options moved into the coherent LAN/DHCP NVRAM snapshot.
assert "dnsmasq_read_integer_range_option(" not in SERVICES
assert "dnsmasq_read_integer_boolean_option(" not in SERVICES

prepare = function_body(
    SERVICES, "prepare_dns_dhcpd(int is_ap_mode, int *service_enabled)")
compact = "".join(prepare.split())
assert "dhcp_nvram_snapshot.dhcp_verbose" in prepare
assert "dhcp_nvram_snapshot.dhcp_lease" in prepare
assert "dhcp_nvram_snapshot.dhcp_filter_aaaa_enabled" in prepare
assert "dhcp_nvram_snapshot.dhcp_all_servers_enabled" in prepare
assert "dhcp_nvram_snapshot.dhcp_strict_order_enabled" in prepare
assert "dhcp_nvram_snapshot.dhcp_stop_dns_rebind_enabled" in prepare
assert "dhcp_nvram_snapshot.dhcp_proxy_dnssec_enabled" in prepare
# Prohibit independent readers for all DHCP directive selectors, including
# feature-gated WINS and VLMCSD options.
for key in (
    "dhcp_lease", "dhcp_verbose", "dhcp_filter_aaaa",
    "dhcp_all_servers", "dhcp_strict_order",
    "dhcp_stop_dns_rebind", "dhcp_proxy_dnssec",
    "wins_enable", "vlmcsd_enable",
):
    for helper in (
        "dnsmasq_read_integer_range_option",
        "dnsmasq_read_boolean_option",
        "dnsmasq_read_integer_boolean_option",
        "dnsmasq_read_string_option",
    ):
        assert helper + '("' + key + '"' not in compact, (helper, key)
assert 'nvram_get_int("dhcp_verbose")' not in prepare
assert 'nvram_get_int("dhcp_lease")' not in prepare


startup_snapshot = function_body(
    POLICY, "dnsmasq_startup_nvram_snapshot_read(")
startup_compact = "".join(startup_snapshot.split())
for token in (
    'rc_wan_nvram_copy_value(get_value,context,"wan_route_x",wan_route_mode,sizeof(wan_route_mode))',
    'rc_ap_mode_read_status(1,0,wan_route_mode,&snapshot_ap_mode)',
    'rc_ap_mode_snapshot_matches(is_ap_mode,snapshot_ap_mode)',
):
    assert token in startup_compact, token
assert startup_compact.index("begin_transaction(context)") < startup_compact.index(
    'rc_wan_nvram_copy_value(get_value,context,"wan_route_x",wan_route_mode,sizeof(wan_route_mode))')
assert startup_compact.index(
    'rc_wan_nvram_copy_value(get_value,context,"wan_route_x",wan_route_mode,sizeof(wan_route_mode))'
) < startup_compact.index("rc_ap_mode_read_status(") < startup_compact.index(
    "rc_ap_mode_snapshot_matches(") < startup_compact.index(
    "dnsmasq_dhcp_config_nvram_snapshot_read(")
assert "test_dnsmasq_startup_snapshot_rejects_stale_ap_router_mode" in TEST
assert "test_dnsmasq_startup_snapshot_rejects_stale_ap_router_mode();" in TEST
assert "test_dnsmasq_startup_snapshot_accepts_matching_ap_mode_and_missing_router_default" in TEST
assert "test_dnsmasq_startup_snapshot_mode_read_failure_closes_and_clears();" in TEST

snapshot = function_body(POLICY, "dnsmasq_dhcp_config_nvram_snapshot_read(")
for token in (
    'fields[count].param_name = "lan_ipaddr"',
    'fields[count].param_name = "lan_netmask"',
    'fields[count].param_name = "lan_domain"',
    'fields[count].param_name = "dhcp_start"',
    'fields[count].param_name = "dhcp_end"',
    'fields[count].param_name = "dhcp_gateway_x"',
    'fields[count].param_name = "dhcp_dns1_x"',
    'fields[count].param_name = "dhcp_dns2_x"',
    'fields[count].param_name = "dhcp_dns3_x"',
    'fields[count].param_name = "dhcp_wins_x"',
    'get_value(context, "lan_dhcpd_x", &value)',
    'get_value(context, "lan_proto_x", &value)',
    'get_value(context, "dhcp_enable_x", &value)',
    'get_value(context, "dhcp_filter_aaaa", &value)',
    'get_value(context, "dhcp_all_servers", &value)',
    'get_value(context, "dhcp_strict_order", &value)',
    'get_value(context, "dhcp_stop_dns_rebind", &value)',
    'get_value(context, "dhcp_proxy_dnssec", &value)',
    'get_value(context, "dhcp_lease", &value)',
    'get_value(context, "dhcp_verbose", &value)',
    'get_value(context, "wins_enable", &value)',
    'get_value(context, "vlmcsd_enable", &value)',
    "wins_ipv4_validator(snapshot->dhcp_wins)",
    "dnsmasq_nvram_boolean_selector_status(",
    "value, SAMBA_WINS_ENABLE_DEFAULT, &snapshot->wins_enabled",
    "dnsmasq_nvram_integer_range_status(",
    "begin_transaction(context)",
    "end_transaction(context)",
    "rc_wan_nvram_copy_value(",
    "dnsmasq_nvram_option_status(",
    "dnsmasq_nvram_invmatch_status(",
    "snapshot->dhcp_enabled = dhcp_enabled",
    "if (status != 0)",
    "memset(snapshot, 0, sizeof(*snapshot))",
):
    assert token in snapshot, token

wins_selector = function_body(POLICY, "dnsmasq_nvram_boolean_selector_status(")
assert "parsed != 0 && parsed != 1" in wins_selector
assert "*enabled = parsed;" in wins_selector
assert "test_wins_enable_selector_rejects_non_boolean_values" in TEST
assert "test_wins_enable_selector_rejects_non_boolean_values();" in TEST
assert 'invalid_wins_values[] = { "2", "-1", "2x" }' in TEST

for marker in (
    "test_dhcp_snapshot_copies_rotating_cache_as_one_tuple",
    "test_dhcp_snapshot_rejects_invalid_lease_and_verbose_values",
    "test_ap_dhcp_snapshot_copies_selector_and_lan_tuple_together",
    "test_ap_dhcp_snapshot_preserves_missing_protocol_default",
    "test_ap_dhcp_snapshot_skips_unused_protocol_when_server_disabled",
    "test_ap_dhcp_snapshot_read_failure_closes_and_clears",
    "test_dhcp_snapshot_skips_optional_keys_when_dhcp_disabled",
    "test_dhcp_snapshot_read_and_close_errors_invalidate_all_values",
    "test_dhcp_snapshot_begin_and_truncation_errors_fail_closed",
    "test_dhcp_snapshot_captures_feature_selectors_in_one_generation",
    "test_missing_wins_selector_uses_samba_default",
    "test_dhcp_snapshot_skips_unused_wins_selector_and_disabled_features",
    "test_dhcp_snapshot_feature_selector_errors_close_and_clear",
):
    assert marker in TEST and marker + "();" in TEST, marker

snapshot_call = compact.index("dnsmasq_startup_nvram_snapshot_read(")
assert "&static_host_nvram_snapshot" in compact
assert "i_dhcp_enable = dhcp_nvram_snapshot.dhcp_enabled;" in prepare
assert "is_dhcpd_enabled_status(" not in prepare
assert "dhcp_nvram_snapshot.dhcp_verbose" in prepare
assert "dhcp_nvram_snapshot.dhcp_lease" in prepare
fill_static = compact.index("fill_static_ethers(")
router_hosts = compact.index("update_hosts_router(")
config_stage = compact.index("dnsmasq_file_open(config_path)")
assert snapshot_call < fill_static < router_hosts < config_stage

for key in (
    "lan_ipaddr", "lan_netmask", "lan_domain", "dhcp_start", "dhcp_end",
    "dhcp_gateway_x", "dhcp_dns1_x", "dhcp_dns2_x", "dhcp_dns3_x", "dhcp_wins_x",
):
    assert 'nvram_safe_get("' + key + '")' not in prepare, key
for token in (
    "dhcp_nvram_snapshot.dhcp_gateway",
    "dhcp_nvram_snapshot.dhcp_dns1",
    "dhcp_nvram_snapshot.dhcp_dns2",
    "dhcp_nvram_snapshot.dhcp_dns3",
    "dhcp_nvram_snapshot.dhcp_wins",
):
    assert token in prepare, token
assert 'nvram_get_int("vlmcsd_enable")' not in prepare
assert 'dnsmasq_read_integer_boolean_option("wins_enable"' not in compact
assert 'dnsmasq_read_integer_range_option("vlmcsd_enable"' not in compact
assert "dhcp_nvram_snapshot.wins_enabled" in prepare
assert "dhcp_nvram_snapshot.vlmcsd_mode" in prepare
assert '"vlmcsd_enable"' in snapshot
assert '"wins_enable"' in snapshot
snapshot_compact = "".join(snapshot.split())
assert "if(status==0&&read_vlmcsd_mode)" in snapshot_compact
assert "test_vlmcsd_selector_is_snapshotted_without_dhcp_server" in TEST
assert "test_vlmcsd_selector_is_snapshotted_without_dhcp_server();" in TEST
assert "test_vlmcsd_selector_errors_fail_closed_when_dhcp_disabled" in TEST
assert "test_vlmcsd_selector_errors_fail_closed_when_dhcp_disabled();" in TEST
assert 'process_inventory_scan("vlmcsd", &vlmcsd_snapshot)' in prepare
assert "vlmcsd_presence == PROCESS_PRESENCE_RUNNING" in prepare
assert "dnsmasq_vlmcsd_srv_record_should_publish(vlmcsd_mode,vlmcsd_running)" in compact
assert 'process_inventory_scan("nmbd", &nmbd_snapshot)' in prepare
assert "nmbd_presence == PROCESS_PRESENCE_RUNNING" in prepare
assert "dnsmasq_wins_option_should_publish_local(wins_enabled,wins_nmbd_running)" in compact
assert "test_wins_option_requires_live_nmbd" in TEST
assert "test_wins_option_requires_live_nmbd();" in TEST
assert "if(is_valid_ipv4(wins))" in compact
router_boot = function_body(RC_BOOT, "init_router(void)")
assert router_boot.index("dnsmasq_start_status = start_dns_dhcpd(is_ap_mode)") < router_boot.index(
    "wins_start_status = start_wins();"
) < router_boot.index("wins_dns_refresh_status = restart_dhcpd()")
nmbd_notify_start = RC_BOOT.index(
    "else if (strcmp(entry->d_name, RCN_RESTART_NMBD) == 0)"
)
wins_notify_start = RC_BOOT.index(
    "else if (strcmp(entry->d_name, RCN_RESTART_WINS) == 0)",
    nmbd_notify_start
)
nmbd_notify = RC_BOOT[nmbd_notify_start:wins_notify_start]
assert nmbd_notify.index("restart_nmbd()") < nmbd_notify.index("restart_dhcpd()")
assert "action_result = rc_notify_merge_action_result(action_result, restart_nmbd());" in nmbd_notify
assert "action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());" in nmbd_notify

wins_notify_end = RC_BOOT.index("#endif", wins_notify_start)
wins_notify = RC_BOOT[wins_notify_start:wins_notify_end]
assert wins_notify.index("restart_nmbd()") < wins_notify.index("restart_dhcpd()") < wins_notify.index("reapply_vpn_server()")
assert "action_result = rc_notify_merge_action_result(action_result, restart_nmbd());" in wins_notify
assert "action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());" in wins_notify
assert "action_result = rc_notify_merge_action_result(action_result, reapply_vpn_server());" in wins_notify

vlmcsd_notify_start = RC_BOOT.index(
    "else if (strcmp(entry->d_name, RCN_RESTART_VLMCSD) == 0)"
)
vlmcsd_notify_end = RC_BOOT.index("#endif", vlmcsd_notify_start)
vlmcsd_notify = RC_BOOT[vlmcsd_notify_start:vlmcsd_notify_end]
assert vlmcsd_notify.index("restart_vlmcsd()") < vlmcsd_notify.index("restart_dhcpd()")
assert "action_result = rc_notify_merge_action_result(action_result, restart_vlmcsd());" in vlmcsd_notify
assert "action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());" in vlmcsd_notify

assert "test_vlmcsd_srv_record_requires_live_daemon" in TEST
assert "test_vlmcsd_srv_record_requires_live_daemon();" in TEST
vlmcsd_boot = function_body(BOOT_SERVICES, "start_services_once(int is_ap_mode,")
assert vlmcsd_boot.index("vlmcsd_start_status = start_vlmcsd();") < vlmcsd_boot.index(
    "vlmcsd_dns_refresh_status = restart_dhcpd()"
)
assert "vlmcsd_dns_refresh_status" in vlmcsd_boot
runtime_policy = function_body(
    BOOT_SERVICES, "services_refresh_protected_listeners_runtime_policy("
)
runtime_stop_call = runtime_policy.index(
    "services_stop_protected_listeners_on_revoke(allow_listeners)"
)
runtime_dns_refresh_gate = runtime_policy.index(
    "if (!allow_listeners) {", runtime_stop_call
)
runtime_dns_refresh_call = runtime_policy.index(
    "vlmcsd_dns_refresh_status = restart_dhcpd()", runtime_dns_refresh_gate
)
assert runtime_stop_call < runtime_dns_refresh_gate < runtime_dns_refresh_call
assert "DNSMasq KMS discovery refresh after listener revocation failed" in runtime_policy
assert "vlmcsd_dns_refresh_errno" in runtime_policy
assert "return rc_first_service_start_status(" in runtime_policy
assert "vlmcsd_dns_refresh_status" in runtime_policy[
    runtime_policy.index("return rc_first_service_start_status("):
]
assert compact.index("srv-host=%s.%s,%s,%d") < compact.index("is_dhcp_used=0;if(i_dhcp_enable){")
assert '#include "samba_config_mode_policy.h"' in POLICY
assert snapshot_call < fill_static

for token in (
    "api_result == 0",
    "rc_wan_nvram_read_int_status(",
    "parsed < minimum || parsed > maximum",
    "return ERANGE;",
):
    assert token in POLICY, token

for token in (
    "test_checked_integer_range_options",
    '"120", 0, 120, 604800',
    '"604800", 0, 120, 604800',
    '"604801", 0, 120, 604800',
    'test_checked_string_option_and_output_preservation',
):
    assert token in TEST, token

assert "scripts/check_dnsmasq_integer_options.py" in WORKFLOW
assert "Verify DHCP integer snapshots precede generated-file changes" in WORKFLOW

mac_validator = STATIC_HOST_POLICY.split("dnsmasq_static_mac_is_valid(", 1)[1].split(
    "/* system() returns", 1
)[0]
assert "if (!mac || strlen(mac) != 12)" in mac_validator
assert mac_validator.index("strlen(mac) != 12") < mac_validator.index("for (i = 0; i < 12; i++)")
assert "char empty[1]" in STATIC_HOST_TEST
assert "char one_digit[2]" in STATIC_HOST_TEST
assert "char five_digits[6]" in STATIC_HOST_TEST
assert "char eleven_digits[12]" in STATIC_HOST_TEST
static_host_snapshot = function_body(
    STATIC_HOST_NVRAM_POLICY, "dnsmasq_static_host_nvram_snapshot_read_in_transaction(")
static_host_wrapper = function_body(
    STATIC_HOST_NVRAM_POLICY, "dnsmasq_static_host_nvram_snapshot_read(")
static_host_builder = function_body(
    SERVICES, "fill_static_ethers(const char *lan_ip, const char *lan_mask,")
assert "rc_wan_nvram_copy_value(" in static_host_snapshot
assert "rc_wan_nvram_parse_int_value(" in static_host_snapshot
assert "end_transaction(context)" not in static_host_snapshot
assert "begin_transaction(context)" in static_host_wrapper
assert "dnsmasq_static_host_nvram_snapshot_read_in_transaction(" in static_host_wrapper
assert "end_transaction(context)" in static_host_wrapper
assert "memset(snapshot, 0, sizeof(*snapshot))" in static_host_snapshot
assert "errno = status;" in static_host_snapshot
assert "item_count = DNSMASQ_STATIC_HOST_MAX" in static_host_snapshot
assert "snapshot->arp_enabled != 0" in static_host_snapshot
assert "snapshot->arp_enabled != 1" in static_host_snapshot
assert "test_invalid_arp_enable_flag_fails_closed" in STATIC_HOST_NVRAM_TEST
assert "test_invalid_arp_enable_flag_fails_closed();" in STATIC_HOST_NVRAM_TEST
assert "dnsmasq_static_host_nvram_snapshot_read(" not in static_host_builder
assert "dnsmasq_static_host_nvram_snapshot_read_in_transaction(" not in static_host_builder
assert "dnsmasq_file_open(" in static_host_builder
assert "nvram_snapshot->entries[j].mac" in static_host_builder
assert "nvram_snapshot->entries[j].ip" in static_host_builder
assert "nvram_snapshot->entries[j].hostname" in static_host_builder
assert "nvram_get_int(" not in static_host_builder
assert "nvram_safe_get(" not in static_host_builder
assert "nvram_snapshot->entries[j].mac" in static_host_builder
assert "nvram_snapshot->entries[j].ip" in static_host_builder
assert "nvram_snapshot->entries[j].hostname" in static_host_builder
for marker in (
    "test_success_copies_rotating_cache_values_atomically",
    "test_missing_keys_keep_disabled_and_empty_defaults",
    "test_read_error_invalidates_snapshot_and_closes_transaction",
    "test_end_and_begin_failures_are_fail_closed",
    "test_malformed_and_oversized_values_fail_closed",
    "test_item_count_is_bounded",
):
    assert marker in STATIC_HOST_NVRAM_TEST, marker
assert "trunk/user/rc/src/dnsmasq_static_host_nvram_policy.h" in WORKFLOW
assert "trunk/user/rc/src/tests/dnsmasq_static_host_nvram_policy.c" in WORKFLOW
assert "Compile and run checked static-host NVRAM snapshot regression" in WORKFLOW
assert "dnsmasq_dhcp6_nvram_snapshot_read" in POLICY
for token in (
    "test_dhcp6_snapshot_copies_stateful_values_and_parses_bounds",
    "test_dhcp6_snapshot_preserves_mode_defaults_and_skips_unused_keys",
    "test_dhcp6_snapshot_defaults_and_rejects_invalid_ranges",
    "test_dhcp6_snapshot_read_and_close_failures_clear_all_fields",
    "test_dhcp6_snapshot_rejects_invalid_mode_and_arguments",
):
    assert token in TEST
assert "net_lan6.c" in WORKFLOW

startup_signature_start = POLICY.index("dnsmasq_startup_nvram_snapshot_read(")
startup_signature_end = POLICY.index("{", startup_signature_start)
startup_signature = POLICY[startup_signature_start:startup_signature_end]
startup_snapshot = function_body(POLICY, "dnsmasq_startup_nvram_snapshot_read(")
for token in (
    "struct dnsmasq_static_host_nvram_snapshot *static_host_snapshot",
    "int read_ipv6",
):
    assert token in startup_signature, token
for token in (
    "dnsmasq_static_host_nvram_snapshot_read_in_transaction(",
    "begin_transaction(context)",
    "end_transaction(context)",
):
    assert token in startup_snapshot, token
assert startup_snapshot.index("dnsmasq_dhcp_config_nvram_snapshot_read(") < startup_snapshot.index(
    "dnsmasq_static_host_nvram_snapshot_read_in_transaction("
) < startup_snapshot.index("end_transaction(context)")

split_dns_snapshot = function_body(POLICY, "dnsmasq_split_dns_nvram_snapshot_read(")
for token in (
    'fields[0].param_name = "vpnc_pdns"',
    'fields[1].param_name = "vpnc_dom_t"',
    'fields[2].param_name = "vpnc_dns_t"',
    'fields[3].param_name = "wanx_domain"',
    'fields[4].param_name = "wanx_dns"',
    "rc_wan_nvram_copy_snapshot(",
    "rc_wan_nvram_parse_int_snapshot(",
    "if (status != 0) {\n\t\tmemset(snapshot, 0, sizeof(*snapshot));\n\t\treturn status;\n\t}",
    "memset(snapshot, 0, sizeof(*snapshot))",
    "vpn_private_dns > 0",
):
    assert token in split_dns_snapshot, token

split_dns_publish = function_body(SERVICES, "fill_dnsmasq_servers_status(int *changed)")
split_dns_legacy_wrapper = function_body(SERVICES, "fill_dnsmasq_servers(void)")
assert "return fill_dnsmasq_servers_status(NULL);" in split_dns_legacy_wrapper
assert "*changed = 0;" in split_dns_publish
assert "dnsmasq_file_contents_equal(DNS_SERVERS_FILE, servers_path)" in split_dns_publish
assert "*changed = 1;" in split_dns_publish
assert "dnsmasq_split_dns_nvram_snapshot_read(" in split_dns_publish
assert split_dns_publish.index('file_lock("dservers")') < split_dns_publish.index(
    "dnsmasq_split_dns_nvram_snapshot_read("
) < split_dns_publish.index("dnsmasq_file_open(servers_path)")
for key in ("vpnc_pdns", "vpnc_dom_t", "vpnc_dns_t", "wanx_domain", "wanx_dns"):
    assert f'nvram_safe_get("{key}")' not in split_dns_publish, key
assert 'nvram_get_int("vpnc_pdns")' not in split_dns_publish
for token in (
    "nvram_snapshot.vpn_private_dns_enabled",
    "nvram_snapshot.vpn_domain",
    "nvram_snapshot.vpn_dns_servers",
    "nvram_snapshot.man_domain",
    "nvram_snapshot.man_dns_servers",
    "file_unlock(lock);",
    "preserving existing server file",
):
    assert token in split_dns_publish, token
split_dns_zero_helper = function_body(TEST, "dnsmasq_split_dns_snapshot_is_zero(")
assert "dnsmasq_split_dns_field_is_zero(" in split_dns_zero_helper
assert "assert(dnsmasq_split_dns_snapshot_is_zero(&snapshot));" in TEST

for marker in (
    "test_split_dns_snapshot_copies_one_generation",
    "test_split_dns_snapshot_preserves_missing_and_nonpositive_defaults",
    "test_split_dns_snapshot_read_failure_at_every_key_invalidates_tuple",
    "test_split_dns_snapshot_begin_close_and_parse_errors_fail_closed",
    "test_split_dns_snapshot_rejects_oversized_domain_and_server_lists",
):
    assert marker in TEST and marker + "();" in TEST, marker

print("DNSMasq checked DHCP integer options, bounded MAC validation and fail-closed static-host NVRAM snapshots: PASS")

# Atomic DNSMasq publication must persist the staged inode and both rename
# directory entries; otherwise power loss can lose a just-published config.
dnsmasq_file_helper = (ROOT / "trunk/user/rc/src/dnsmasq_file.h").read_text()
dnsmasq_file_test = (ROOT / "trunk/user/rc/src/tests/dnsmasq_file.c").read_text()
sync_directory = function_body(
    dnsmasq_file_helper, "dnsmasq_file_sync_directory(const char *directory)")
sync_parent = function_body(
    dnsmasq_file_helper, "dnsmasq_file_sync_parent(const char *path)")
fsync_retry = function_body(
    dnsmasq_file_helper, "dnsmasq_file_fsync_with_retry(int fd)")
publish = function_body(
    dnsmasq_file_helper, "dnsmasq_file_publish_internal(FILE *fp, char *path")
retry_policy = (ROOT / "trunk/user/rc/src/rc_io_retry_policy.h").read_text()
assert "O_DIRECTORY | O_NOFOLLOW" in sync_directory
assert "rc_io_open_with_retry(directory, flags," in sync_directory
assert "DNSMASQ_FILE_DIRECTORY_OPEN" in sync_directory
assert "dnsmasq_file_sync_directory(parent)" in sync_parent
assert "dnsmasq_file_fsync_with_retry(fd)" in sync_directory
assert sync_directory.index("dnsmasq_file_fsync_with_retry(fd)") < sync_directory.index("close(fd)")
assert "DNSMASQ_FILE_FSYNC(fd)" in fsync_retry
assert "rc_io_retry_on_eintr(errno, &interruptions)" in fsync_retry
assert "RC_IO_MAX_EINTR_RETRIES" in retry_policy
assert "dnsmasq_file_fsync_with_retry(fileno(fp))" in publish
assert publish.index("dnsmasq_file_fsync_with_retry(fileno(fp))") < publish.rindex("if (fclose(fp) != 0)")
assert "strrchr(parent, '/')" in sync_parent
assert "dnsmasq_file_sync_directory(parent)" in sync_parent
assert publish.index("fflush(fp)") < publish.index("fchmod(fileno(fp), mode)")
assert publish.index("fchmod(fileno(fp), mode)") < publish.index("dnsmasq_file_fsync_with_retry(fileno(fp))")
assert publish.index("dnsmasq_file_fsync_with_retry(fileno(fp))") < publish.rindex("if (fclose(fp) != 0)")
assert publish.index("fclose(fp)") < publish.index("rename(path, destination)")
assert publish.index("rename(path, destination)") < publish.index(
    "dnsmasq_file_sync_parent(destination)")
assert publish.index("dnsmasq_file_sync_parent(destination)") < publish.index(
    "dnsmasq_file_sync_parent(path)")
assert "test_dnsmasq_file_directory_sync_helpers" in dnsmasq_file_test
assert dnsmasq_file_test.index("test_dnsmasq_file_directory_sync_helpers(directory)") > dnsmasq_file_test.index(
    "assert(mkdtemp(directory) != NULL)")
print("DNSMasq staged publication file and directory durability contract: PASS")

# Rollback hard links must be stable before their destinations are replaced,
# and restoring them must persist the rename/unlink before reporting success.
backup_create = function_body(
    dnsmasq_file_helper, "dnsmasq_file_backup_create(const char *destination")
backup_restore = function_body(
    dnsmasq_file_helper, "dnsmasq_file_backup_restore(const char *destination")
assert backup_create.index("link(destination, backup_path)") < backup_create.index(
    "dnsmasq_file_sync_parent(destination)")
assert backup_create.index("dnsmasq_file_sync_parent(destination)") < backup_create.index(
    "dnsmasq_file_sync_parent(backup_path)")
assert backup_create.index("dnsmasq_file_sync_parent(backup_path)") < backup_create.index(
    "return 1")
assert backup_restore.index("rename(backup_path, destination)") < backup_restore.index(
    "dnsmasq_file_sync_parent(destination)")
assert backup_restore.index("dnsmasq_file_sync_parent(destination)") < backup_restore.index(
    "dnsmasq_file_sync_parent(backup_path)")
assert backup_restore.index("dnsmasq_file_sync_parent(backup_path)") < backup_restore.index(
    "backup_path[0] = '\\0'")
assert backup_restore.index("unlink(destination)") < backup_restore.rindex(
    "dnsmasq_file_sync_parent(destination)")
print("DNSMasq rollback snapshot and restore durability contract: PASS")
