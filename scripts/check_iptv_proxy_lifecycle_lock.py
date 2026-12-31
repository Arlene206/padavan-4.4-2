#!/usr/bin/env python3
"""Verify serialized IPTV proxy lifecycle entry points and shared lock policy."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
NET = (RC / "net.c").read_text()
NET_WAN = (RC / "net_wan.c").read_text()
SERVICES = (RC / "services.c").read_text()
RC_H = (RC / "rc.h").read_text()
LOCK = (RC / "iptv_proxy_lifecycle_lock.h").read_text()
IPTV_POLICY = (RC / "iptv_proxy_nvram_policy.h").read_text()
UDPXY_SNAPSHOT_POLICY = (RC / "iptv_proxy_udpxy_nvram_snapshot_policy.h").read_text()
TEST = (RC / "tests/iptv_proxy_lifecycle_lock.c").read_text()
IPTV_TEST = (RC / "tests/iptv_proxy_nvram_policy.c").read_text()
RETRY = (RC / "lifecycle_lock_retry_policy.h").read_text()


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    mode = 0
    index = opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if mode == 0:
            if char == "/" and nxt == "*":
                mode = 3
                index += 1
            elif char == "/" and nxt == "/":
                mode = 4
                index += 1
            elif char == '"':
                mode = 1
            elif char == "'":
                mode = 2
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif mode in (1, 2):
            if char == chr(92):
                index += 1
            elif (mode == 1 and char == '"') or (mode == 2 and char == "'"):
                mode = 0
        elif mode == 3 and char == "*" and nxt == "/":
            mode = 0
            index += 1
        elif mode == 4 and char == chr(10):
            mode = 0
        index += 1
    raise AssertionError("unterminated function: " + signature)


def ordered(source, *markers):
    positions = [source.index(marker) for marker in markers]
    assert positions == sorted(positions), (markers, positions)


assert '#include "iptv_proxy_lifecycle_lock.h"' in NET
for token in ("IPTV_PROXY_LIFECYCLE_LOCK_FILE", "O_NOFOLLOW | O_CLOEXEC",
              "st.st_nlink != 1", "st.st_uid != geteuid()",
              "(st.st_mode & 077) != 0", "F_SETLK", "errno = EBUSY",
              "service_wait_seconds(1)"):
    assert token in LOCK, token
assert "unlink(" not in LOCK
assert "rc_lifecycle_lock_retry_interrupted(&interruptions)" in LOCK
assert "RC_LIFECYCLE_LOCK_MAX_INTERRUPTS" in RETRY
for token in ("test_exclusive_process_lock", "test_interrupted_lock_retries_are_bounded",
              "test_invalid_paths_are_rejected",
              "test_interrupted_service_wait_retries_remaining_time"):
    assert token in TEST
for token in ("test_bridge_dependent_proxy_start_requires_complete_readiness",
              "test_existing_proxy_is_preserved_when_bridge_config_fails",
              "test_existing_proxy_is_preserved_when_live_bridge_is_not_ready",
              "test_existing_proxy_stops_only_after_successful_bridge_preflight"):
    assert token in IPTV_TEST

wrappers = (
    ("stop_udpxy(void)", "stop_udpxy_locked()", '"stop udpxy"'),
    ("start_udpxy(char *wan_ifname)", "start_udpxy_locked(wan_ifname)", '"start udpxy"'),
    ("stop_xupnpd(void)", "stop_xupnpd_locked()", '"stop xupnpd"'),
    ("start_xupnpd(char *wan_ifname)", "start_xupnpd_locked(wan_ifname)", '"start xupnpd"'),
    ("stop_igmpproxy(char *wan_ifname)", "stop_igmpproxy_locked(wan_ifname)", '"stop igmpproxy and IPTV proxies"'),
    ("start_igmpproxy(char *wan_ifname)", "start_igmpproxy_locked(wan_ifname)", '"start igmpproxy and IPTV proxies"'),
    ("restart_iptv(int is_ap_mode)", "restart_iptv_locked(is_ap_mode)", '"restart IPTV proxies"'),
    ("start_iptv_proxies(char *wan_ifname)", "start_udpxy_locked(wan_ifname)", '"start IPTV proxy set"'),
)
for signature, internal, operation in wrappers:
    entry = body(NET, signature)
    if signature in (
            "start_udpxy(char *wan_ifname)",
            "start_xupnpd(char *wan_ifname)",
            "start_iptv_proxies(char *wan_ifname)"):
        # Standalone bridge-bound starts and the combined boot entry point
        # must check LAN readiness while holding the lifecycle lock.
        entry_compact = "".join(entry.split())
        ordered(entry_compact,
                "net_iptv_proxy_lifecycle_lock_acquire(",
                "iptv_proxy_bridge_preflight_status()",
                "returnnet_iptv_proxy_lifecycle_lock_finish(lock_fd,readiness_status",
                "".join(internal.split()),
                "returnnet_iptv_proxy_lifecycle_lock_finish(lock_fd,status")
        assert "if(readiness_status!=0)" in entry_compact
    else:
        ordered(entry, "net_iptv_proxy_lifecycle_lock_acquire(", internal,
                "net_iptv_proxy_lifecycle_lock_finish(")
    assert operation in entry

proxy_set = body(NET, "start_iptv_proxies(char *wan_ifname)")
proxy_set_compact = "".join(proxy_set.split())
assert "iptv_proxy_bridge_preflight_status()" in proxy_set_compact
assert proxy_set_compact.index("iptv_proxy_bridge_preflight_status()") < proxy_set_compact.index(
    "start_udpxy_locked(wan_ifname)"
)
assert "if(readiness_status!=0)" in proxy_set_compact
assert "start_udpxy_locked(wan_ifname)" in proxy_set
assert "start_xupnpd_locked(wan_ifname)" in proxy_set
assert "intlock_fd,status,readiness_status,udpxy_start_errno;" in proxy_set_compact
assert "errno=0;status=start_udpxy_locked(wan_ifname);udpxy_start_errno=errno;" in proxy_set_compact
assert (
    "status=rc_service_start_status_with_errno(0,status,udpxy_start_errno);"
) in proxy_set_compact
assert "intxupnpd_start_status,xupnpd_start_errno;" in proxy_set_compact
assert (
    "errno=0;xupnpd_start_status=start_xupnpd_locked(wan_ifname);"
    "xupnpd_start_errno=errno;"
) in proxy_set_compact
assert (
    "status=rc_service_start_status_with_errno("
    "status,xupnpd_start_status,xupnpd_start_errno);"
) in proxy_set_compact
assert "rc_first_service_start_status(" not in proxy_set

proxy_lock_finish = body(NET, "net_iptv_proxy_lifecycle_lock_finish(int lock_fd")
release_errno_capture = proxy_lock_finish.index(
    "release_errno = errno > 0 ? errno : EIO;"
)
lock_failure_guard = proxy_lock_finish.index("if (status == 0)")
lock_log = proxy_lock_finish.index(
    '"IPTV proxy %s failed: lifecycle lock release status=%d"'
)
errno_after_log = proxy_lock_finish.index("errno = release_errno;", lock_log)
lock_failure_return = proxy_lock_finish.index("return -1;", errno_after_log)
assert (
    release_errno_capture
    < lock_failure_guard
    < lock_log
    < errno_after_log
    < lock_failure_return
)
primary_log = proxy_lock_finish.index(
    '"IPTV proxy %s also failed to release lifecycle lock'
)
primary_errno_restore = proxy_lock_finish.index("errno = saved_errno;", primary_log)
primary_status_return = proxy_lock_finish.index("return status;", primary_errno_restore)
assert lock_log < primary_log < primary_errno_restore < primary_status_return

boot_start = body(SERVICES, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
boot_start_compact = "".join(boot_start.split())
assert "intiptv_start_status,iptv_start_errno;" in boot_start_compact
assert (
    "errno=0;iptv_start_status=start_iptv_proxies(IFNAME_BR);"
    "iptv_start_errno=errno;"
) in boot_start_compact
assert (
    "start_status=rc_service_start_status_with_errno("
    "start_status,iptv_start_status,iptv_start_errno);"
) in boot_start_compact
assert "rc_first_service_start_status(start_status,start_iptv_proxies(IFNAME_BR))" not in boot_start_compact

for signature, internal in (
    ("start_udpxy(char *wan_ifname)", "start_udpxy_locked(wan_ifname)"),
    ("start_xupnpd(char *wan_ifname)", "start_xupnpd_locked(wan_ifname)"),
):
    standalone_start = body(NET, signature)
    standalone_compact = "".join(standalone_start.split())
    gate = "iptv_proxy_bridge_preflight_status()"
    assert gate in standalone_compact
    assert standalone_compact.index(gate) < standalone_compact.index(internal)
    assert "returnnet_iptv_proxy_lifecycle_lock_finish(lock_fd,readiness_status" in standalone_compact
preflight = body(NET, "iptv_proxy_bridge_preflight_status(void)")
preflight_compact = "".join(preflight.split())
ordered(preflight_compact,
        "iptv_proxy_bridge_start_status(0,lan_interface_readiness_status())",
        "get_ap_mode_status(&is_ap_mode)",
        "iptv_proxy_bridge_start_status(status,0)",
        "config_bridge(is_ap_mode)")
config_bridge_status = preflight_compact.index("status=config_bridge(is_ap_mode);")
bridge_config_gate = preflight_compact.index(
    "status=iptv_proxy_bridge_start_status(status,0);", config_bridge_status
)
assert config_bridge_status < bridge_config_gate
assert preflight_compact.rindex("returnstatus;") > bridge_config_gate
assert "LAN interface readiness is not confirmed" in preflight
assert "AP/router mode cannot be verified" in preflight
assert "LAN bridge configuration is incomplete" in preflight

igmpproxy_start = body(NET, "start_igmpproxy_locked(char *wan_ifname)")
igmpproxy_start_compact = "".join(igmpproxy_start.split())
ordered(igmpproxy_start_compact,
        "net_iptv_proxy_nvram_settings_read(&settings)",
        "iptv_proxy_bridge_preflight_status()",
        "start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)")
assert "bridge_readiness_status = iptv_proxy_bridge_preflight_status();" in igmpproxy_start
assert "start_igmpproxy_with_settings_locked(wan_ifname, &settings, 0)" not in igmpproxy_start

# IPTV HTTP daemons use the common protected-listener firewall gate.
assert "int services_protected_listener_start_status(const char *service_name);" in RC_H
assert "static int\\nservices_protected_listener_start_status(" not in SERVICES
gate_start = SERVICES.rindex("services_protected_listener_start_status(const char *service_name)")
listener_gate = body(SERVICES[gate_start:], "services_protected_listener_start_status(")
assert "get_ap_mode_status(&is_ap_mode)" in listener_gate
assert "firewall_startup_policy_protected_listener_live_start_status(" in listener_gate
assert "firewall_startup_policy_runtime_listener_mode_state_matches(" in listener_gate
assert "protected_listeners_boot_start_allowed = 0;" in listener_gate
assert "test_protected_listener_live_mode_gate_requires_containment" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)
assert 'services_protected_listener_start_status("UDPXY")' in NET
assert 'services_protected_listener_start_status("XUPnPD")' in NET

# Config staging happens after the first gate; require a fresh authorization
# read at each launch boundary while the proxy lifecycle lock is still held.
udpxy_start = body(NET, "start_udpxy_locked(char *wan_ifname)")
udpxy_gates = [
    index for index in range(len(udpxy_start))
    if udpxy_start.startswith('services_protected_listener_start_status("UDPXY")', index)
]
assert len(udpxy_gates) == 2
udpxy_final_gate = udpxy_gates[-1]
udpxy_launch = min(
    index for marker in ('eval("/usr/sbin/udpxy"', 'eval("/usr/bin/msd_lite"')
    if (index := udpxy_start.find(marker)) >= 0
)
udpxy_initial_snapshot = udpxy_start.index(
    "net_iptv_proxy_udpxy_nvram_snapshot_read("
)
udpxy_process_scan = udpxy_start.index("iptv_proxy_process_presence(")
udpxy_full_snapshot = udpxy_start.index(
    "net_iptv_proxy_udpxy_nvram_snapshot_read(",
    udpxy_initial_snapshot + 1,
)
assert udpxy_initial_snapshot < udpxy_gates[0] < udpxy_process_scan
assert udpxy_process_scan < udpxy_full_snapshot < udpxy_final_gate
for marker in ('"udpxy_enable_x"', '"udpxy_clients"', '"udpxy_renew_period"'):
    assert marker in UDPXY_SNAPSHOT_POLICY, marker
assert (
    "msd_lite_config_publish(" not in udpxy_start
    or udpxy_start.index("msd_lite_config_publish(") < udpxy_final_gate
)
udpxy_marker = udpxy_start.index("iptv_proxy_msd_lite_marker_publish(")
udpxy_status_normalization = udpxy_start.index(
    "rc_service_eval_failure_errno(launch_status, errno)"
)
assert udpxy_final_gate < udpxy_marker < udpxy_launch < udpxy_status_normalization
assert "refusing %s launch after runtime listener authorization was revoked" in udpxy_start

xupnpd_start = body(NET, "start_xupnpd_locked(char *wan_ifname)")
xupnpd_gates = [
    index for index in range(len(xupnpd_start))
    if xupnpd_start.startswith('services_protected_listener_start_status("XUPnPD")', index)
]
assert len(xupnpd_gates) == 2
xupnpd_final_gate = xupnpd_gates[-1]
xupnpd_final_scan = xupnpd_start.rindex("xupnpd_process_presence(NULL, &scan_error)")
xupnpd_launch = min(
    index for marker in ('eval("/usr/bin/xupnpd")', 'system("/usr/bin/xupnpd &")')
    if (index := xupnpd_start.find(marker)) >= 0
)
assert xupnpd_gates[0] < xupnpd_start.index("xupnpd_process_presence(")
assert xupnpd_final_scan < xupnpd_final_gate < xupnpd_launch
assert "refusing xupnpd launch after runtime listener authorization was revoked" in xupnpd_start

protected_array_start = SERVICES.index(
    "services_protected_listener_boot_stop_functions[] = {"
)
protected_array_end = SERVICES.index("};", protected_array_start)
protected_listener_stops = SERVICES[protected_array_start:protected_array_end]
assert "stop_udpxy" in protected_listener_stops
assert "#if defined(APP_XUPNPD)" in protected_listener_stops
assert "stop_xupnpd" in protected_listener_stops
assert "int start_iptv_proxies(char *wan_ifname);" in RC_H
assert "start_iptv_proxies(IFNAME_BR)" in SERVICES
assert "start_udpxy(IFNAME_BR)" not in SERVICES
assert "start_xupnpd(IFNAME_BR)" not in SERVICES

composite = body(NET, "start_igmpproxy_with_settings_locked(")
for token in ("stop_igmpproxy(", "start_udpxy(", "start_xupnpd(",
              "stop_igmpproxy_with_viptv_locked("):
    assert token not in composite
for token in ("iptv_proxy_restart_stop_after_preflight(",
              "iptv_proxy_stop_request_run",
              "start_udpxy_locked(wan_ifname)", "start_xupnpd_locked(wan_ifname)"):
    assert token in composite

stop_adapter = body(NET, "iptv_proxy_stop_request_run(void *context)")
assert "stop_igmpproxy_with_viptv_locked(" in stop_adapter
assert "request->wan_ifname" in stop_adapter
assert "request->viptv_ifname" in stop_adapter

stop_policy = body(IPTV_POLICY, "iptv_proxy_restart_stop_after_preflight(")
ordered(stop_policy, "if (bridge_readiness_status != 0)",
        "if (!stop_operation)", "return stop_operation(context);")

composite_compact = "".join(composite.split())
ordered(composite_compact,
        "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())",
        "iptv_proxy_restart_stop_after_preflight(",
        "start_udpxy_locked(wan_ifname)")

restart = body(NET, "restart_iptv_locked(int is_ap_mode)")
restart_compact = "".join(restart.split())
assert restart.count("int bridge_readiness_status") == 1, (
    "restart_iptv_locked must declare its bridge-readiness status only once"
)
for token in ("stop_igmpproxy(", "stop_igmpproxy_locked(",
              "start_udpxy(", "start_xupnpd(",
              "start_igmpproxy_with_settings("):
    assert token not in restart
for token in ("iptv_proxy_restart_stop_after_preflight(",
              "iptv_proxy_stop_request_run",
              "start_igmpproxy_with_settings_locked("):
    assert token in restart
ordered(restart_compact,
        "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())",
        "iptv_proxy_restart_stop_after_preflight(",
        "start_udpxy_locked(IFNAME_BR)")


# WAN teardown must let callback processes use the proxy lock before
# acquiring that lock itself. udhcpc deconfig handlers synchronously call
# stop_igmpproxy(), so holding the barrier while waiting for udhcpc deadlocks.
assert '#include "iptv_proxy_lifecycle_lock.h"' in NET_WAN
assert "int stop_iptv_proxies_locked_for_wan_teardown(void);" in RC_H
wan_stop_wrapper = body(NET_WAN, "stop_wan(void)")
wan_stop_wrapper_compact = "".join(wan_stop_wrapper.split())
assert "iptv_proxy_lifecycle_lock_acquire(" not in wan_stop_wrapper_compact
assert "iptv_proxy_lifecycle_lock_release(" not in wan_stop_wrapper_compact
assert 'run_wan_stop_under_vpn_lifecycle_lock(stop_wan_locked,"WANstop")' in wan_stop_wrapper_compact

wan_stop = body(NET_WAN, "stop_wan_locked(void)")
wan_stop_compact = "".join(wan_stop.split())
dhcp_signal_wan = wan_stop_compact.index(
    'signal_services_with_pidfiles_argv2(wan_udhcpc_pidfiles,"udhcpc",man_ifname,SIGUSR2)'
)
dhcp_signal_viptv = wan_stop_compact.index(
    'signal_services_with_pidfiles_argv2(viptv_udhcpc_pidfiles,"udhcpc",viptv_ifname,SIGUSR2)'
)
dhcp_grace = wan_stop_compact.index(
    "service_wait_microseconds(300000U)", dhcp_signal_viptv
)
dhcp_stop_wan = wan_stop_compact.index(
    'kill_services_with_pidfiles_argv2(NULL,wan_udhcpc_pidfiles,"udhcpc",man_ifname,0,30,0)',
    dhcp_grace,
)
dhcp_stop_viptv = wan_stop_compact.index(
    'kill_services_with_pidfiles_argv2(NULL,viptv_udhcpc_pidfiles,"udhcpc",viptv_ifname,0,30,0)',
    dhcp_stop_wan,
)
iptv_acquire = wan_stop_compact.index(
    "iptv_proxy_lifecycle_lock_acquire()", dhcp_stop_viptv
)
iptv_stop_position = wan_stop_compact.index(
    "stop_iptv_proxies_locked_for_wan_teardown()", iptv_acquire
)
wan_daemon_stop_position = wan_stop_compact.index(
    "kill_services(svcs_wan,3,1)", iptv_stop_position
)
ifdown = wan_stop_compact.index(
    "wan_teardown_ifdown_interfaces(", wan_daemon_stop_position
)
clear_state = wan_stop_compact.index("clear_wan_state_status()", ifdown)
success_release = wan_stop_compact.index(
    "iptv_proxy_lifecycle_lock_release(iptv_lock_fd)", clear_state
)
success_return = wan_stop_compact.index("return0;", success_release)
abort_label = wan_stop_compact.index("abort_resume_detect:")
abort_release = wan_stop_compact.index(
    "iptv_proxy_lifecycle_lock_release(iptv_lock_fd)", abort_label
)
resume_monitor = wan_stop_compact.index(
    "notify_run_detect_internet(2)", abort_release
)
assert (
    dhcp_signal_wan < dhcp_signal_viptv < dhcp_grace <
    dhcp_stop_wan < dhcp_stop_viptv < iptv_acquire < iptv_stop_position
)
assert "signal_services_with_pidfiles(" not in wan_stop_compact
assert "kill_services_with_pidfiles(" not in wan_stop_compact
assert iptv_stop_position < wan_daemon_stop_position < ifdown < clear_state < success_release < success_return
assert abort_label < abort_release < resume_monitor
assert "intiptv_lock_fd=-1;" in wan_stop_compact
assert "if(iptv_lock_fd>=0)" in wan_stop_compact
assert "iptv_stop_status!=0" in wan_stop_compact
assert "rc_first_service_start_status(iptv_stop_status,operation_status)" in wan_stop_compact
wan_daemon_group = wan_stop.split("char* svcs_wan[] =", 1)[1].split("};", 1)[0]
for proxy_name in ('"igmpproxy"', '"xupnpd"', '"udpxy"', '"msd_lite"'):
    assert proxy_name not in wan_daemon_group, (
        "WAN daemon group must use identity-checked proxy stop for " + proxy_name
    )

wan_proxy_adapter = body(NET, "stop_iptv_proxies_locked_for_wan_teardown(void)")
assert "return stop_igmpproxy_locked(NULL);" in wan_proxy_adapter
assert "net_iptv_proxy_lifecycle_lock_acquire(" not in wan_proxy_adapter
viptv_bound = body(NET_WAN, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)")
assert "multicast_status = start_igmpproxy(man_ifname);" in viptv_bound
viptv_deconfig = body(NET_WAN, "udhcpc_viptv_deconfig(char *man_ifname)")
assert "multicast_status = stop_igmpproxy(man_ifname);" in viptv_deconfig
wan_down = body(NET_WAN, "static int\nwan_down_internal(char *wan_ifname, int unit, int is_static,")
assert "route_status = stop_igmpproxy(wan_ifname);" in wan_down

print("IPTV callback-before-WAN-stop lock ordering and checked proxy shutdown contract: PASS")
