#!/usr/bin/env python3
"""Verify detached startup readiness for UDPXY, MSD Lite and IGMPproxy."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
net = (RC / "net.c").read_text()
policy = (RC / "detached_daemon_start_policy.h").read_text()
test = (RC / "tests/detached_daemon_start_policy.c").read_text()
udpxy = (ROOT / "trunk/user/udpxy/src/udpxy.c").read_text()


def function_body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start + len(signature))
    depth = 0
    state = "code"
    index = brace
    while index < len(text):
        char = text[index]
        nxt = text[index + 1] if index + 1 < len(text) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                index += 1
            elif char == "/" and nxt == "/":
                state = "line"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return text[brace + 1:index]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            index += 1
        elif state == "line" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function: " + signature)


presence = function_body(net, "iptv_proxy_process_presence(void *context, int *scan_error)")
assert "process_inventory_scan(process_name, &snapshot)" in presence
assert "process_snapshot_release(&snapshot)" in presence
assert "PROCESS_PRESENCE_UNKNOWN" in presence
wait = function_body(net, "iptv_proxy_process_wait(void *context, unsigned int seconds)")
assert "return service_wait_seconds(seconds);" in wait
assert "sleep(" not in wait
assert "errno = EINTR;" not in wait
wait_policy = (RC / "service_wait_policy.h").read_text()
wait_test = (RC / "tests/service_wait_policy.c").read_text()
assert "service_wait_seconds_with" in wait_policy
assert "SERVICE_WAIT_MAX_INTERRUPTS" in wait_policy
assert "seconds = remaining;" in wait_policy
assert "test_sleep_eintr_retries_use_unslept_remainder" in wait_test
assert "test_repeated_sleep_eintr_is_bounded" in wait_test
confirm = function_body(net, "iptv_proxy_confirm_started(const char *process_name, int launch_status)")
assert "detached_daemon_start_postcondition_with_ops(" in confirm
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in confirm
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in confirm
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in confirm

startup = function_body(net, "start_udpxy_locked(char *wan_ifname)")
assert 'process_name = "msd_lite";' in startup
assert 'process_name = "udpxy";' in startup
assert "iptv_proxy_process_presence((void *)process_name, &scan_error)" in startup
assert "PROCESS_PRESENCE_UNKNOWN" in startup
assert "process_state != PROCESS_PRESENCE_ABSENT" in startup
assert startup.index("iptv_proxy_process_presence(") < startup.index("msd_lite_config_publish(")
assert startup.index("iptv_proxy_process_presence(") < startup.index('eval("/usr/sbin/udpxy"')
assert 'eval("/usr/bin/msd_lite", "-d", "-c", msd_lite_conf)' in startup
assert 'char msd_lite_conf[] = "/etc/storage/msd_lite.conf";' in startup
assert 'eval("/usr/sbin/udpxy"' in startup
assert "launch_status = iptv_proxy_confirm_started(process_name, launch_status);" in startup
assert "return launch_status;" in startup

# Reject malformed or oversized caller interfaces before process inventory,
# MSD Lite configuration publication, or either daemon launch.
startup_compact = " ".join(startup.split())
assert "char validated_wan_ifname[16];" in startup
assert "struct iptv_proxy_udpxy_nvram_snapshot launch_snapshot;" in startup
assert "int port = 0, port_status, port_enabled, interface_status, listener_status;" in startup
ifname_validation = startup_compact.index(
    "interface_status = wan_ifname_copy(validated_wan_ifname, sizeof(validated_wan_ifname), wan_ifname)"
)
disabled_gate = startup_compact.index("if (!port_enabled)")
listener_gate = startup_compact.index('services_protected_listener_start_status("UDPXY")')
process_scan = startup_compact.index("iptv_proxy_process_presence((void *)process_name, &scan_error)")
assert disabled_gate < listener_gate < ifname_validation < process_scan
assert "if (interface_status != 0)" in startup_compact
assert "invalid WAN interface name" in startup
assert "msd_lite_config_publish( src_conf, msd_lite_conf, validated_wan_ifname, port)" in startup_compact
assert '"-m", validated_wan_ifname' in startup_compact
assert '"-m", wan_ifname' not in startup_compact
assert '#include "wan_ifname_policy.h"' in net
ifname_policy = (RC / "wan_ifname_policy.h").read_text()
ifname_test = (RC / "tests/wan_ifname_policy.c").read_text()
assert "wan_ifname_copy" in ifname_policy
assert "test_empty_and_invalid_tokens_are_rejected" in ifname_test
assert "test_kernel_sized_boundary_is_enforced" in ifname_test

# The upstream daemon defaults to detaching when root; -T explicitly opts out.
assert "custom_log = 0, no_daemon = 0, pidfile_owned = 0;" in udpxy
assert "case 'T': no_daemon = 1;" in udpxy
assert 'if( 0 == geteuid() )' in udpxy
assert "if( !no_daemon )" in udpxy
assert "daemonize(0, g_flog)" in udpxy
assert "test_delayed_daemon_appearance_is_accepted" in test
assert "test_absent_child_times_out" in test
assert "test_unknown_inventory_fails_closed" in test
assert "test_wait_interruption_and_invalid_arguments_fail" in test
assert "Detached-daemon startup postcondition regression: PASS" in test
assert "detached_daemon_start_rollback_with_ops" in policy
assert "test_failed_start_rolls_back_and_preserves_primary_error" in test
assert "test_running_child_after_failed_cleanup_keeps_primary_status" in test
assert "test_unknown_rollback_inventory_preserves_primary_status" in test
rollback_stop = function_body(net, "iptv_proxy_process_stop(void *context)")
rollback = function_body(net, "iptv_proxy_rollback_failed_start(")
assert "kill_services(service_names, 3, 1)" in rollback_stop
rollback_compact = "".join(rollback.split())
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in rollback_compact
assert "intstop_status=0;" in rollback_compact
assert "intstop_errno=0;" in rollback_compact
assert "&stop_status,&stop_errno,&final_state,&scan_error" in rollback_compact
assert "stop_errno=%d" in rollback_compact
assert "saved_errno=errno;" in rollback_compact
assert "errno=saved_errno;" in rollback_compact
assert "iptv_proxy_process_wait" in rollback
assert "PROCESS_PRESENCE_ABSENT" in rollback
for marker in (
    "test_late_child_after_initial_rollback_is_stopped",
    "test_rollback_grace_requires_absence_to_remain_stable",
    "test_late_child_that_resists_retry_remains_reported_running",
    "test_rollback_grace_unknown_or_wait_error_never_confirms_absence",
    "test_rollback_grace_unknown_then_absent_remains_unknown",
    "test_rollback_initial_unknown_then_absent_remains_unknown",
):
    assert marker in test, marker
igmpproxy_start = function_body(net, "start_igmpproxy_with_settings_locked(char *wan_ifname,")
igmpproxy_start_wrapper = function_body(net, "start_igmpproxy_locked(char *wan_ifname)")
iptv_stop_adapter = function_body(net, "iptv_proxy_stop_request_run(void *context)")
xupnpd_start = function_body(net, "start_xupnpd_locked(char *wan_ifname)")

assert "iptv_proxy_rollback_failed_start(" in startup
assert "iptv_proxy_rollback_failed_start(" in igmpproxy_start
igmpproxy_wrapper_compact = " ".join(igmpproxy_start_wrapper.split())
assert "net_iptv_proxy_nvram_settings_read(&settings)" in igmpproxy_wrapper_compact
assert "bridge_readiness_status = iptv_proxy_bridge_preflight_status();" in igmpproxy_start_wrapper
assert "start_igmpproxy_with_settings_locked( wan_ifname, &settings, bridge_readiness_status)" in igmpproxy_wrapper_compact
assert igmpproxy_wrapper_compact.index("net_iptv_proxy_nvram_settings_read(&settings)") < \
    igmpproxy_wrapper_compact.index("bridge_readiness_status = iptv_proxy_bridge_preflight_status();") < \
    igmpproxy_wrapper_compact.index("start_igmpproxy_with_settings_locked( wan_ifname, &settings, bridge_readiness_status)")
assert "nvram_" not in igmpproxy_start
assert "iptv_proxy_rollback_failed_start(" in xupnpd_start
assert "PKG_VERSION:=0.3" in (ROOT / "trunk/user/igmpproxy/Makefile").read_text()
assert 'iptv_proxy_process_presence((void *)"igmpproxy", &scan_error)' in igmpproxy_start
assert "PROCESS_PRESENCE_UNKNOWN" in igmpproxy_start
assert "process_state != PROCESS_PRESENCE_ABSENT" in igmpproxy_start
assert igmpproxy_start.index("iptv_proxy_process_presence(") < igmpproxy_start.index("igmpproxy_config_publish(")
assert 'eval("/bin/igmpproxy", igmpproxy_conf)' in igmpproxy_start
assert 'iptv_proxy_confirm_started("igmpproxy", launch_status)' in igmpproxy_start
assert "return rc_first_service_start_status(start_status, launch_status);" in igmpproxy_start

# The same caller-supplied interface feeds IGMPproxy, UDPXY and optional XUPnPD.
# Validate once before VLAN/daemon transitions, then bind config and child starts
# to the validated stack snapshot.
igmpproxy_start_compact = " ".join(igmpproxy_start.split())
assert "char validated_wan_ifname[IFNAMSIZ];" in igmpproxy_start
igmp_ifname_validation = igmpproxy_start_compact.index(
    "interface_status = wan_ifname_copy(validated_wan_ifname, sizeof(validated_wan_ifname), wan_ifname)"
)
igmp_ifname_binding = igmpproxy_start_compact.index("wan_ifname = validated_wan_ifname")
igmp_vlan_probe = igmpproxy_start_compact.index("inspect_vlan_iface(settings->viptv_ifname, &vlan_exists)")
igmp_proxy_stop = igmpproxy_start_compact.index("iptv_proxy_restart_stop_after_preflight(")
igmp_config_publish = igmpproxy_start_compact.index("igmpproxy_config_publish( igmpproxy_conf, &config_values, &retained_config_path, &config_cleanup_status)")
assert igmp_ifname_validation < igmp_ifname_binding < igmp_vlan_probe < igmp_proxy_stop < igmp_config_publish
assert "stop_igmpproxy_with_viptv_locked(" in iptv_stop_adapter
assert "config_values.upstream_interface = wan_ifname;" in igmpproxy_start_compact
assert "recovery file retained at %s" in igmpproxy_start
assert "free(retained_config_path);" in igmpproxy_start
assert "start_udpxy_locked(wan_ifname)" in igmpproxy_start_compact
igmp_bridge_gate = igmpproxy_start_compact.index(
    "iptv_proxy_bridge_start_status( bridge_config_status, lan_interface_readiness_status())"
)
igmp_listener_start = igmpproxy_start_compact.index("start_udpxy_locked(wan_ifname)")
assert igmp_bridge_gate < igmp_proxy_stop < igmp_listener_start
igmp_signature_start = net.index(
    "start_igmpproxy_with_settings_locked(char *wan_ifname,"
)
igmp_signature_end = net.index("{", igmp_signature_start)
igmp_signature = " ".join(net[igmp_signature_start:igmp_signature_end].split())
assert "int bridge_config_status" in igmp_signature
assert "start_xupnpd_locked(wan_ifname)" in igmpproxy_start_compact
assert "if (interface_status != 0)" in igmpproxy_start_compact

option_policy = (RC / "iptv_proxy_udpxy_option_policy.h").read_text()
option_test = (RC / "tests/iptv_proxy_udpxy_option_policy.c").read_text()
snapshot_policy = (RC / "iptv_proxy_udpxy_nvram_snapshot_policy.h").read_text()
snapshot_test = (RC / "tests/iptv_proxy_udpxy_nvram_snapshot_policy.c").read_text()
udpxy_options = (ROOT / "trunk/user/udpxy/src/uopt.h").read_text()
assert "MIN_CLIENT_COUNT       = 1;" in udpxy_options
assert "MAX_CLIENT_COUNT       = 5000;" in udpxy_options
assert "DEFAULT_CLIENT_COUNT   = 3;" in udpxy_options
assert "MIN_MCAST_REFRESH = 30;" in udpxy
assert "MAX_MCAST_REFRESH = 64000;" in udpxy
assert "iptv_proxy_udpxy_parse_bounded_decimal" in option_policy
assert "value > (maximum - digit) / 10U" in option_policy
assert "IPTV_PROXY_UDPXY_CLIENTS_DEFAULT 3U" in option_policy
assert "IPTV_PROXY_UDPXY_MCAST_REFRESH_DEFAULT 0U" in option_policy
assert "period != 0 && period < IPTV_PROXY_UDPXY_MCAST_REFRESH_MIN" in option_policy
assert 'check_clients("2147483648", ERANGE, 0U)' in option_test
assert 'check_refresh("65536", ERANGE, 0U)' in option_test
assert "UDPXY launcher option validation regression: PASS" in option_test
snapshot_reader = function_body(net, "net_iptv_proxy_udpxy_nvram_snapshot_read(")
assert "iptv_proxy_udpxy_nvram_snapshot_read(" in snapshot_reader
assert "net_nvram_transaction_begin" in snapshot_reader
assert "net_nvram_transaction_get" in snapshot_reader
assert "net_nvram_transaction_end" in snapshot_reader
for marker in (
    '"udpxy_enable_x"',
    '"udpxy_clients"',
    '"udpxy_renew_period"',
    "iptv_proxy_enable_port_status",
    "iptv_proxy_udpxy_clients_status",
    "iptv_proxy_udpxy_mcast_refresh_status",
    "end_transaction(context)",
    "memset(snapshot, 0, sizeof(*snapshot))",
):
    assert marker in snapshot_policy, marker
for marker in (
    "test_full_snapshot_remains_one_generation",
    "test_disabled_snapshot_skips_optional_options",
    "test_msd_lite_snapshot_skips_udp_options",
    "test_missing_optional_options_keep_legacy_defaults",
    "test_each_required_read_failure_invalidates_and_closes",
    "test_invalid_input_fails_closed_before_optional_reads",
    "test_begin_and_end_errors_are_reported",
    "UDPXY transactional launch NVRAM snapshot regression: PASS",
):
    assert marker in snapshot_test, marker
startup_compact = " ".join(startup.split())
initial_snapshot = startup_compact.index(
    "net_iptv_proxy_udpxy_nvram_snapshot_read( &launch_snapshot, 0)"
)
process_scan = startup_compact.index("iptv_proxy_process_presence((void *)process_name, &scan_error)")
full_snapshot = startup_compact.index(
    "net_iptv_proxy_udpxy_nvram_snapshot_read( &launch_snapshot, 1)"
)
clients_normalize = startup_compact.index('snprintf(udpxy_clients, sizeof(udpxy_clients), "%u"')
refresh_normalize = startup_compact.index('snprintf(udpxy_renew_period, sizeof(udpxy_renew_period), "%u"')
launch = startup.index('eval("/usr/sbin/udpxy"')
msd_launch = startup.index('eval("/usr/bin/msd_lite"')
msd_config = startup.index("msd_lite_config_publish(")
final_authorization_gate = startup.rindex('services_protected_listener_start_status("UDPXY")')
marker_publish = startup.index("iptv_proxy_msd_lite_marker_publish(")
assert initial_snapshot < startup_compact.index("if (!port_enabled)") < process_scan
assert process_scan < full_snapshot < clients_normalize < refresh_normalize < final_authorization_gate
assert '"udpxy_clients"' not in startup and '"udpxy_renew_period"' not in startup
assert msd_config < final_authorization_gate < marker_publish < msd_launch
assert final_authorization_gate < marker_publish < launch

print("UDPXY, MSD Lite and IGMPproxy detached startup readiness/fail-closed preflight: PASS")
