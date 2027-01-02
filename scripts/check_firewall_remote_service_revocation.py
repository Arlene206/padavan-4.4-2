#!/usr/bin/env python3
"""Check remote VPN listener revocation and fail-closed start boundaries."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
SERVICES = (RC / "services.c").read_text()
VPN = (RC / "vpn_server.c").read_text()
POLICY = (RC / "firewall_startup_policy.h").read_text()
HEADER = (RC / "rc.h").read_text()
WAN_SOURCE = (RC / "net_wan.c").read_text()
STORAGE_SOURCE = (RC / "services_stor.c").read_text()
COMMON_SOURCE = (RC / "common_ex.c").read_text()
SERVICES_EX = (RC / "services_ex.c").read_text()
ROUTER_SOURCE = (RC / "rc.c").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    state = "code"
    escaped = False
    for pos in range(brace, len(source)):
        char = source[pos]
        following = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and following == "/":
                state = "code"
        elif state in ("string", "character"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (
                state == "character" and char == "'"
            ):
                state = "code"
        elif char == "/" and following == "/":
            state = "line"
        elif char == "/" and following == "*":
            state = "block"
        elif char == '"':
            state = "string"
        elif char == "'":
            state = "character"
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


def compact(source: str) -> str:
    return "".join(source.split())


refresh = body(SERVICES, "services_refresh_protected_listeners_runtime_policy(")
assert "firewall_startup_policy_remote_service_runtime_refresh_allowed(" in refresh
assert "remote_authorization_status" in refresh
assert "services_set_vpn_server_runtime_start_allowed(allow_remote_listeners)" in refresh
assert "firewall_startup_policy_remote_listener_effective_allow(" in refresh
assert "services_stop_remote_listeners_on_revoke(remote_runtime_start_allowed)" in refresh

refresh_compact = compact(refresh)
assert (
    "errno=0;stop_status=services_stop_protected_listeners_on_revoke(allow_listeners);"
    "stop_errno=errno;"
) in refresh_compact
pending_optware_check = refresh_compact.index(
    "optware_status=services_pending_optware_revoke_status();"
)
remote_stop_call = refresh_compact.index(
    "remote_stop_status=services_stop_remote_listeners_on_revoke(remote_runtime_start_allowed);"
)
assert refresh_compact.index("stop_errno=errno;") < pending_optware_check < remote_stop_call
assert "if(stop_status==0)" in refresh_compact[:pending_optware_check]
assert "protected_listeners_boot_start_allowed=0;" in refresh_compact
assert "firewall_startup_policy_listener_groups_contained(" in refresh_compact
pending_optware = compact(
    body(SERVICES, "services_pending_optware_revoke_status(void)")
)
pending_optware_source = body(
    SERVICES, "services_pending_optware_revoke_status(void)"
)
assert "firewall_startup_policy_collect_status_probe_failures(" in pending_optware
assert "services_probe_rwfs_optware_firewall_revoke" in pending_optware
assert "services_probe_storage_optware_firewall_revoke" in pending_optware
assert "sizeof(probes)/sizeof(probes[0])" in pending_optware
assert "if(status!=0)returnstatus;" not in pending_optware
assert "rwfs_optware_firewall_revoke_status()" in body(
    SERVICES, "services_probe_rwfs_optware_firewall_revoke(void *context)"
)
assert "storage_optware_firewall_revoke_status()" in body(
    SERVICES, "services_probe_storage_optware_firewall_revoke(void *context)"
)
probe_collector = compact(
    body(POLICY, "firewall_startup_policy_collect_status_probe_failures(")
)
assert "for(i=0;i<probe_count;i++)" in probe_collector
assert "status=probes[i](context)" in probe_collector
assert "if(status!=0&&first_status==0)" in probe_collector
assert "errno=first_status!=0?first_errno:incoming_errno;" in probe_collector
startup_test = (RC / "tests/firewall_startup_policy.c").read_text()
for marker in (
    "test_independent_status_probes_all_run_and_preserve_first_failure",
    "test_independent_status_probes_normalize_errno_statuses",
    "test_independent_status_probes_restore_errno_on_success",
    "test_independent_status_probes_reject_invalid_input_and_continue",
):
    assert marker in startup_test
storage_status_prototype = HEADER.index(
    "int storage_optware_firewall_revoke_status(void);"
)
storage_status_guard = HEADER.rfind(
    "#if defined(USE_STORAGE)", 0, storage_status_prototype
)
storage_status_guard_end = HEADER.index("#endif", storage_status_prototype)
assert storage_status_guard >= 0 and storage_status_guard_end > storage_status_prototype

rwfs_revoke_status = compact(
    body(COMMON_SOURCE, "rwfs_optware_firewall_revoke_status(void)")
)
assert "intstop_required=rwfs_optware_revoke_pending;" in rwfs_revoke_status
assert "intstop_complete=rwfs_optware_revoke_contained;" in rwfs_revoke_status
assert refresh_compact.index("listener_groups_contained=") < refresh_compact.index(
    "protected_listeners_runtime_mode_state="
)
assert "test_runtime_listener_mode_promotion_requires_every_group_contained" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)
assert refresh_compact.index("stop_errno=errno;") < refresh_compact.index("remote_stop_status=")
assert refresh_compact.index("remote_stop_errno=errno;") < refresh_compact.index(
    "if(stop_status!=0)"
)
assert "rc_service_lifecycle_restore_errno(stop_errno);" in refresh
assert "rc_service_lifecycle_restore_errno(remote_stop_errno);" in refresh
assert refresh_compact.index("rc_service_lifecycle_restore_errno(stop_errno);") < refresh_compact.index(
    "returnrc_first_service_start_status("
)

stop_policy = compact(
    body(POLICY, "firewall_startup_policy_stop_protected_listeners_if_denied(")
)
protected_start_status = compact(
    body(POLICY, "firewall_startup_policy_protected_listener_start_status(")
)
assert "returnstart_allowed==1?0:EACCES;" in protected_start_status
assert "if(start_allowed==1)return0;" in stop_policy
runtime_mode_state = compact(
    body(POLICY, "firewall_startup_policy_runtime_listener_mode_state_after_refresh(")
)
assert "if(listeners_allowed==1)returnFIREWALL_STARTUP_RUNTIME_MODE_ROUTER_AUTHORIZED;" in runtime_mode_state
assert "if(listeners_allowed==0)returnFIREWALL_STARTUP_RUNTIME_MODE_ROUTER_DENIED;" in runtime_mode_state
assert "returnFIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;" in runtime_mode_state
assert "if(listener_groups_contained!=1)returnFIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;" in runtime_mode_state
assert "errno=0;status=stop_functions[i]();operation_errno=errno;" in stop_policy
assert (
    "first_status=status;first_errno=firewall_startup_policy_listener_stop_error_errno("
    "status,operation_errno);"
) in stop_policy
assert "if(first_status!=0)errno=first_errno;elseerrno=incoming_errno;" in stop_policy

stop_error_errno = compact(
    body(POLICY, "firewall_startup_policy_listener_stop_error_errno(")
)
assert "if(status>0)returnstatus;" in stop_error_errno
assert "if(status==INT_MIN)returnEIO;" in stop_error_errno
assert "if(status<-1)return-status;" in stop_error_errno
assert "returnoperation_errno>0?operation_errno:EIO;" in stop_error_errno

listener_stop_tests = (RC / "tests/firewall_startup_policy.c").read_text()
for case in (
    "test_runtime_listener_stop_normalizes_status_before_errno",
    "runtime_listener_stop_positive_status_with_other_errno",
    "runtime_listener_stop_negative_errno_without_errno",
    "runtime_listener_stop_int_min_with_other_errno",
):
    assert case in listener_stop_tests, "missing listener status regression: " + case
assert "test_runtime_listener_stop_normalizes_status_before_errno();" in listener_stop_tests
assert "test_runtime_listener_stop_noncanonical_allow_status_fails_closed" in listener_stop_tests
assert "test_runtime_listener_stop_noncanonical_allow_status_fails_closed();" in listener_stop_tests
assert "test_runtime_listener_mode_state_fails_closed_on_noncanonical_grant" in listener_stop_tests
assert "test_runtime_listener_mode_state_fails_closed_on_noncanonical_grant();" in listener_stop_tests
assert "test_runtime_listener_mode_state_rejects_noncanonical_containment" in listener_stop_tests
assert "test_runtime_listener_mode_state_rejects_noncanonical_containment();" in listener_stop_tests

snapshot_remove = compact(
    body(
        (RC / "firewall_ex.c").read_text(),
        "firewall_remove_restore_snapshot(const char *path, void *context)",
    )
)
snapshot_errno_capture = snapshot_remove.index("saved_errno=errno>0?errno:EIO;")
snapshot_log = snapshot_remove.index(
    'logmessage(LOGNAME,"Cannotremovefirewallsnapshot%s(errno=%d)",'
)
snapshot_errno_restore = snapshot_remove.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", snapshot_log
)
snapshot_return = snapshot_remove.index("return-1;", snapshot_errno_restore)
assert (
    snapshot_errno_capture < snapshot_log
    < snapshot_errno_restore < snapshot_return
)

remote_array_start = SERVICES.index("services_remote_listener_boot_stop_functions[] = {")
remote_array_end = SERVICES.index("};", remote_array_start)
remote_stops = SERVICES[remote_array_start:remote_array_end]
remote_stop_body = body(
    SERVICES,
    "static int\nservices_stop_remote_listeners_on_revoke(int allow_remote_listeners)\n{",
)
assert "stop_vpn_server" in remote_stops
assert "#if defined(APP_WIREGUARD)" in remote_stops
assert "stop_wireguard" in remote_stops
assert "firewall_startup_policy_stop_protected_listeners_if_denied(" in remote_stop_body

protected_array_start = SERVICES.index(
    "services_protected_listener_boot_stop_functions[] = {"
)
protected_array_end = SERVICES.index("};", protected_array_start)
protected_stops = SERVICES[protected_array_start:protected_array_end]
for stop_call in (
    "stop_nfsd",
    "stop_aria",
    "request_rwfs_optware_firewall_revoke",
    "request_storage_optware_firewall_revoke",
    "stop_httpd",
    "stop_telnetd",
    "stop_udpxy",
    "stop_smartdns",
    "stop_xupnpd",
    "services_stop_frps",
    "stop_sshd",
    "stop_dnsforwarder",
    "stop_adguardhome",
    "stop_ss",
    "stop_ttyd",
    "stop_aldriver",
    "stop_vlmcsd",
    "stop_iperf3",
):
    assert stop_call in protected_stops
for macro, stop_call in (
    ("USE_STORAGE) && defined(APP_NFSD", "stop_nfsd"),
    ("USE_STORAGE) && defined(APP_ARIA", "stop_aria"),
    ("USE_NAND_FLASH", "request_rwfs_optware_firewall_revoke"),
    ("USE_STORAGE", "request_storage_optware_firewall_revoke"),
    ("APP_SMARTDNS", "stop_smartdns"),
    ("APP_XUPNPD", "stop_xupnpd"),
    ("APP_FRP", "services_stop_frps"),
    ("APP_SSHD", "stop_sshd"),
    ("APP_DNSFORWARDER", "stop_dnsforwarder"),
    ("APP_ADGUARDHOME", "stop_adguardhome"),
    ("APP_SHADOWSOCKS", "stop_ss"),
    ("APP_TTYD", "stop_ttyd"),
    ("APP_ALDRIVER", "stop_aldriver"),
    ("APP_VLMCSD", "stop_vlmcsd"),
    ("APP_IPERF3", "stop_iperf3"),
):
    assert "#if defined(" + macro + ")" in protected_stops
    assert stop_call in protected_stops

boot_preflight = body(
    SERVICES,
    "services_prepare_boot_listener_policy(int allow_protected_listeners,",
)
boot_preflight_compact = compact(boot_preflight)
boot_revoke_latch = boot_preflight_compact.index(
    "vlmcsd_runtime_restart_pending=firewall_startup_policy_protected_listener_restore_pending_after_revoke("
)
boot_containment_call = boot_preflight_compact.index(
    "firewall_startup_policy_stop_boot_listener_groups_if_denied("
)
assert boot_revoke_latch < boot_containment_call
assert "allow_protected_listeners" in boot_preflight_compact[boot_revoke_latch:boot_containment_call]
assert "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_preflight
for token in (
    "&protected_result", "&remote_result", "&upnp_result",
    "services_protected_listener_boot_stop_functions",
    "services_remote_listener_boot_stop_functions",
    "services_upnp_boot_stop_functions",
    "protected_result.saved_errno", "remote_result.saved_errno",
    "upnp_result.saved_errno",
):
    assert token in boot_preflight

upnp_boot_setter = body(SERVICES, "services_set_upnp_boot_start_allowed(")
assert "firewall_startup_policy_boolean_grant_is_allowed(allow_upnp_start)" in upnp_boot_setter
assert "allow_upnp_start != 0" not in upnp_boot_setter
boot_setter = body(SERVICES, "services_set_vpn_server_boot_start_allowed(")
assert "firewall_startup_policy_boolean_grant_is_allowed(allow_vpn_server_start)" in boot_setter
assert "allow_vpn_server_start != 0" not in boot_setter
assert "return services_set_vpn_server_runtime_start_allowed(" in boot_setter
assert "void services_set_vpn_server_boot_start_allowed" not in HEADER
assert "int services_set_vpn_server_boot_start_allowed(int allow_vpn_server_start);" in HEADER
router_boot = body(ROUTER_SOURCE, "init_router(void)")
router_boot_compact = compact(router_boot)
boot_auth_call = router_boot_compact.index(
    "vpn_server_boot_authorization_status=services_set_vpn_server_boot_start_allowed(vpn_server_start_allowed);"
)
boot_auth_errno = router_boot_compact.index(
    "vpn_server_boot_authorization_errno=errno;", boot_auth_call
)
boot_auth_record = router_boot_compact.index(
    "boot_services_status=rc_service_start_status_with_errno(boot_services_status,vpn_server_boot_authorization_status,vpn_server_boot_authorization_errno);",
    boot_auth_errno,
)
boot_containment = router_boot_compact.index("services_prepare_boot_listener_policy(")
assert boot_auth_call < boot_auth_errno < boot_auth_record < boot_containment
assert "VPN boot authorization publication failed" in router_boot
assert "int vpn_server_boot_authorization_status = 0;" in router_boot
assert "int vpn_server_boot_authorization_errno = 0;" in router_boot
runtime_setter = body(
    SERVICES, "services_set_vpn_server_runtime_start_allowed(int allow_vpn_server_start)"
)
assert "allow_vpn_server_start == 1" in runtime_setter
assert "vpn_server_boot_start_allowed == 1" in runtime_setter
remote_gate = body(SERVICES, "services_remote_listener_start_status(")
assert "vpn_server_runtime_start_allowed" in remote_gate
assert "get_ap_mode_status(&is_ap_mode)" in remote_gate
assert "firewall_startup_policy_remote_listener_start_status(" in remote_gate
assert "if (mode_read_status != 0 || is_ap_mode)" in remote_gate
assert "services_set_vpn_server_runtime_start_allowed(0);" in remote_gate
assert "test_remote_listener_start_requires_live_router_mode" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)

# A firewall restore must temporarily revoke remote listener starts and
# re-grant only after a successful router-mode restore.
firewall_restart = body(
    SERVICES_EX,
    "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)"
)
firewall_restart_compact = compact(firewall_restart)
firewall_close = firewall_restart_compact.index(
    "services_set_upnp_runtime_start_allowed(0);"
)
firewall_restore = firewall_restart_compact.index("restart_firewall_rules(&router_mode)")
firewall_revoke_status = firewall_restart_compact.index(
    "vpn_revoke_status=services_set_vpn_server_runtime_start_allowed(0);"
)
firewall_revoke_errno = firewall_restart_compact.index(
    "vpn_revoke_errno=rc_service_start_status_errno(vpn_revoke_status,errno);",
    firewall_revoke_status,
)
firewall_grant = firewall_restart_compact.index(
    "vpn_grant_status=services_set_vpn_server_runtime_start_allowed(router_mode==1&&firewall_status==0&&vpn_revoke_status==0);"
)
assert firewall_close < firewall_revoke_status < firewall_revoke_errno < firewall_restore < firewall_grant
assert "vpn_revoke_status,rc_first_service_start_status(" in firewall_restart_compact
assert "if(vpn_revoke_status!=0)errno=vpn_revoke_errno;" in firewall_restart_compact

locked_restart = body(SERVICES_EX, "restart_firewall_locked(void)")
locked_restart_compact = compact(locked_restart)
locked_close = locked_restart_compact.index(
    "services_set_upnp_runtime_start_allowed(0);"
)
locked_restore = locked_restart_compact.index("restart_firewall_rules(&router_mode)")
locked_revoke = locked_restart_compact.index(
    "vpn_revoke_status=services_set_vpn_server_runtime_start_allowed(0);"
)
locked_grant = locked_restart_compact.index(
    "vpn_grant_status=services_set_vpn_server_runtime_start_allowed(router_mode==1&&firewall_status==0&&vpn_revoke_status==0);"
)
assert locked_close < locked_revoke < locked_restore < locked_grant
assert "return rc_first_service_start_status(" not in locked_restart_compact
assert "status=rc_first_service_start_status(" in locked_restart_compact

protected_gate = body(SERVICES, "services_protected_listener_start_status(const char *service_name)")
assert "get_ap_mode_status(&is_ap_mode)" in protected_gate
assert "firewall_startup_policy_protected_listener_live_start_status(" in protected_gate
assert "FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED" in protected_gate
assert "protected_listeners_boot_start_allowed = 0;" in protected_gate
assert "firewall_startup_policy_runtime_listener_mode_state_matches(" in protected_gate
assert "test_runtime_listener_mode_state_matches_only_contained_mode" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)
assert "test_protected_listener_live_mode_gate_requires_containment" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)

mode_reconcile = body(SERVICES, "services_reconcile_protected_listener_boot_mode(void)")
assert "firewall_startup_policy_runtime_listener_mode_refresh_required(" in mode_reconcile
assert "protected_listeners_runtime_mode_state" in mode_reconcile
assert "test_router_boot_listener_runtime_mode_reconciliation" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)

wireguard_gate = body(SERVICES, "wireguard_start_authorization_status(void)")
assert 'services_remote_listener_start_status("WireGuard")' in wireguard_gate
wireguard_action = compact(body(SERVICES, "wireguard_run_action(const char *action)"))
assert 'eval("/usr/bin/wireguard.sh",action)' in wireguard_action
for signature, action in (("int start_wireguard(void)", "start"), ("int restart_wireguard(void)", "restart")):
    source = compact(body(SERVICES, signature))
    gate = "wireguard_start_authorization_status()"
    dispatch = 'wireguard_run_action("' + action + '")'
    assert gate in source
    assert dispatch in source
    assert source.index(gate) < source.index(dispatch)

vpn_start_body = body(VPN, "start_vpn_server_locked(void)")
vpn_start = compact(vpn_start_body)
assert 'services_remote_listener_start_status("VPN server")' in vpn_start_body
disabled_start_call = 'vpn_server_stop_with_shared_restore_locked("afterdisabledVPNstart")'
assert disabled_start_call in vpn_start
assert (
    vpn_start.index("vpn_server_read_enabled_status(&enabled)")
    < vpn_start.index("if(!enabled)")
    < vpn_start.index(disabled_start_call)
    < vpn_start.index("get_ap_mode_status(&ap_mode)")
)
assert 'vpn_server_stop_with_shared_restore_locked("afterAP-modestartrejection")' in vpn_start
assert 'vpn_server_stop_with_shared_restore_locked("afterremoteVPNauthorizationrejection")' in vpn_start
assert 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverenable-statereadfailure",config_status)' in vpn_start
assert 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverAP-modereadfailure",config_status)' in vpn_start
vpn_start_snapshot_call = "vpn_server_read_start_config_snapshot_status(&enabled,&i_type)"
vpn_start_snapshot_failure = 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverconfigurationsnapshotfailure",config_status)'
assert vpn_start_snapshot_call in vpn_start
assert vpn_start_snapshot_failure in vpn_start
assert (
    vpn_start.index("get_ap_mode_status(&ap_mode)")
    < vpn_start.index(vpn_start_snapshot_call)
    < vpn_start.index(vpn_start_snapshot_failure)
    < vpn_start.index('services_remote_listener_start_status("VPNserver")')
)

# The final enable/backend pair must be read and validated in one NVRAM
# transaction; caller outputs are published only after a successful close.
vpn_snapshot_body = body(
    VPN, "vpn_server_read_start_config_snapshot_status(int *enabled, int *type)"
)
vpn_snapshot = compact(vpn_snapshot_body)
for token in (
    "nvram_transaction_begin(&transaction)",
    'nvram_transaction_get(&transaction,"vpns_enable",&enable_value)',
    "if(result==0&&parsed_enabled)",
    'nvram_transaction_get(&transaction,"vpns_type",&type_value)',
    "vpn_server_config_start_snapshot_status(",
    "nvram_transaction_end(&transaction)",
    "if(end_status!=0&&result==0)",
):
    assert token in vpn_snapshot
vpn_snapshot_fail_closed = (
    "if(result!=0){errno=saved_errno>0?saved_errno:result;returnresult;}"
)
assert vpn_snapshot_fail_closed in vpn_snapshot
assert (
    vpn_snapshot.index("nvram_transaction_end(&transaction)")
    < vpn_snapshot.index(vpn_snapshot_fail_closed)
    < vpn_snapshot.index("*enabled=parsed_enabled")
    < vpn_snapshot.index("*type=parsed_type")
)

vpn_restart = compact(body(VPN, "restart_vpn_server(void)"))
ap_stop_call = 'vpn_server_stop_with_shared_restore_locked("afterAP-moderestartrejection")'
ap_read_failure_call = 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverrestartAP-modereadfailure",ap_mode_status)'
assert ap_stop_call in vpn_restart
assert ap_read_failure_call in vpn_restart
assert "vpn_server_lifecycle_lock_acquire()" in vpn_restart
assert "vpn_server_lifecycle_lock_release(lock_fd)" in vpn_restart
assert vpn_restart.index("vpn_server_lifecycle_lock_acquire()") < vpn_restart.index("get_ap_mode_status(&ap_mode)")
assert vpn_restart.index("get_ap_mode_status(&ap_mode)") < vpn_restart.index(ap_read_failure_call)
assert vpn_restart.index(ap_read_failure_call) < vpn_restart.index("vpn_server_lifecycle_lock_release(lock_fd)")
assert vpn_restart.index(ap_stop_call) < vpn_restart.index(
    "vpn_server_lifecycle_lock_release(lock_fd)", vpn_restart.index(ap_stop_call)
)
assert "stop_vpn_server()" not in vpn_restart
assert "start_vpn_server()" not in vpn_restart

vpn_reapply_body = body(VPN, "reapply_vpn_server_locked(void)")
vpn_reapply = compact(vpn_reapply_body)
assert 'vpn_server_stop_with_shared_restore_locked("afterdisabledVPNreapply")' in vpn_reapply
assert 'vpn_server_stop_with_shared_restore_locked("afterAP-modereapplyrejection")' in vpn_reapply
assert 'services_remote_listener_start_status("VPN server")' in vpn_reapply_body
assert 'vpn_server_stop_with_shared_restore_locked("afterremoteVPNreapplyauthorizationrejection")' in vpn_reapply
assert 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverreapplyenable-statereadfailure",config_status)' in vpn_reapply
assert 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverreapplyAP-modereadfailure",config_status)' in vpn_reapply
reapply_snapshot_call = "vpn_server_read_start_config_snapshot_status(&enabled,&i_type)"
reapply_snapshot_failure = 'vpn_server_stop_after_policy_read_failure_locked("afterVPNserverreapplyconfigurationsnapshotfailure",config_status)'
assert reapply_snapshot_call in vpn_reapply
assert reapply_snapshot_failure in vpn_reapply
assert (
    vpn_reapply.index("get_ap_mode_status(&ap_mode)")
    < vpn_reapply.index(reapply_snapshot_call)
    < vpn_reapply.index(reapply_snapshot_failure)
)
assert vpn_reapply.index(reapply_snapshot_call) < vpn_reapply.index(
    'services_remote_listener_start_status("VPNserver")'
)

assert "int services_remote_listener_start_status(const char *service_name);" in HEADER
assert "int services_set_vpn_server_runtime_start_allowed(int allow_vpn_server_start);" in HEADER
remote_policy = compact(body(POLICY, "firewall_startup_policy_remote_service_runtime_refresh_allowed("))
for token in ("boot_remote_services_allowed==1","current_mode_read_status==0","current_is_ap_mode==0","current_firewall_status==0"):
    assert token in remote_policy
remote_runtime_tests = (RC / "tests/firewall_startup_policy.c").read_text()
assert "firewall_startup_policy_remote_service_runtime_refresh_allowed(2, 0, 0, 0)" in remote_runtime_tests
assert "firewall_startup_policy_remote_service_runtime_refresh_allowed(-1, 0, 0, 0)" in remote_runtime_tests

router_transition_policy = compact(
    body(POLICY, "firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(")
)
for token in (
    "boot_mode_read_status==0", "boot_is_ap_mode!=0",
    "current_mode_read_status==0", "current_is_ap_mode==0",
):
    assert token in router_transition_policy

transition_revoke = body(
    SERVICES,
    "services_revoke_ap_boot_listener_exception_on_router_mode(int mode_read_status,",
)
assert "firewall_startup_policy_router_transition_from_ap_boot_requires_revocation(" in transition_revoke
assert "services_refresh_protected_listeners_runtime_policy(" in transition_revoke
assert "mode_read_status, is_ap_mode, EIO" in transition_revoke
assert "services_revoke_ap_boot_listener_exception_on_router_mode(int mode_read_status, int is_ap_mode);" in HEADER
assert "test_wan_only_router_transition_revokes_ap_boot_listener_exception" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)


# Boot cleanup is a separate fatal pre-service phase.
RC_SOURCE = (RC / "rc.c").read_text()
boot_preflight = body(
    SERVICES,
    "services_prepare_boot_listener_policy(int allow_protected_listeners,",
)
assert "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_preflight
for group in (
    "protected_result.status", "remote_result.status", "upnp_result.status",
    "protected_result.saved_errno", "remote_result.saved_errno", "upnp_result.saved_errno",
):
    assert group in boot_preflight
for group_array in (
    "services_protected_listener_boot_stop_functions",
    "services_remote_listener_boot_stop_functions",
    "services_upnp_boot_stop_functions",
):
    assert group_array in boot_preflight

init_router = body(RC_SOURCE, "init_router(void)")
preflight_call = init_router.index("services_prepare_boot_listener_policy(")
errno_capture = init_router.index("boot_listener_containment_errno = errno;", preflight_call)
fatal_gate = init_router.index("if (boot_listener_containment_status != 0)", preflight_call)
fatal_return = init_router.index("return INIT_ROUTER_RESULT_FATAL;", fatal_gate)
service_start = init_router.index("start_services_once(", preflight_call)
assert preflight_call < errno_capture < fatal_gate < fatal_return < service_start

start_services = body(
    SERVICES, "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
)
for late_stop in (
    "stop_httpd()", "stop_telnetd()", "stop_sshd()", "stop_vpn_server()",
    "stop_wireguard()", "stop_upnp()", "stop_dnsforwarder()", "stop_adguardhome()",
    "stop_ss()", "stop_ttyd()", "stop_aldriver()", "stop_vlmcsd()", "stop_iperf3()",
):
    assert late_stop not in start_services

# A standalone WAN restart can be the only notification delivered for a
# router/AP mode transition. Unknown/AP exits and the AP-boot -> router-mode
# path must revoke the appropriate listener authorization before continuing.
wan_restart = body(
    WAN_SOURCE, "full_restart_wan_with_start_status(int *remote_service_status_out)"
)
wan_restart_compact = compact(wan_restart)
assert "int is_ap_mode = 0, ap_mode_status, ifname_status;" in wan_restart
mode_read = wan_restart_compact.index("ap_mode_status=get_ap_mode_status(&is_ap_mode);")
mode_failure = wan_restart_compact.index("if(ap_mode_status!=0)", mode_read)
mode_failure_refresh = wan_restart_compact.index(
    "services_refresh_protected_listeners_runtime_policy(",
    mode_failure,
)
mode_failure_return = wan_restart_compact.index(
    "returnrc_first_service_start_status(ap_mode_status,listener_policy_status);",
    mode_failure_refresh,
)
assert mode_read < mode_failure < mode_failure_refresh < mode_failure_return
assert "services_refresh_protected_listeners_runtime_policy(ap_mode_status,is_ap_mode,EIO)" in wan_restart_compact
ap_mode_gate = wan_restart_compact.index("if(is_ap_mode)", mode_failure_return)
ap_mode_refresh = wan_restart_compact.index(
    "services_refresh_protected_listeners_runtime_policy(",
    ap_mode_gate,
)
ap_mode_return = wan_restart_compact.index(
    "returnlistener_policy_status;", ap_mode_refresh
)
assert ap_mode_gate < ap_mode_refresh < ap_mode_return
assert "services_refresh_protected_listeners_runtime_policy(0,is_ap_mode,EIO)" in wan_restart_compact
router_transition_revoke = wan_restart_compact.index(
    "services_revoke_ap_boot_listener_exception_on_router_mode(ap_mode_status,is_ap_mode);",
    ap_mode_return,
)
router_transition_failure = wan_restart_compact.index(
    "if(listener_policy_status!=0)", router_transition_revoke
)
route_interface_read = wan_restart_compact.index(
    'get_wan_unit_value_copy_status(0,"ifname",man_ifname_nvram,sizeof(man_ifname_nvram));',
    router_transition_failure,
)
assert ap_mode_return < router_transition_revoke < router_transition_failure < route_interface_read


# Aria2 enables RPC on all interfaces. Require firewall authorization before
# any process-presence fast path, and register its locked stop for revocation.
aria_start_body = body(
    STORAGE_SOURCE, "run_aria_with_enable_state(int *started, int service_enabled)"
)
aria_start = compact(aria_start_body)
aria_support = aria_start.index("storage_daemon_binary_support_status(")
aria_authorization = aria_start.index(
    'services_protected_listener_start_status("Aria")'
)
aria_process_probe = aria_start.index("process_state=is_aria_run();")
assert aria_support < aria_authorization < aria_process_probe
assert "if(authorization_status!=0)returnauthorization_status;" in aria_start


# NFS RPC services also use wildcard listeners. Gate export publication/start
# on the same firewall snapshot, and keep stop_nfsd in the revocation registry.
nfs_start_body = body(STORAGE_SOURCE, "run_nfsd_enabled_locked(int enabled)")
nfs_start = compact(nfs_start_body)
nfs_authorization = nfs_start.index(
    'services_protected_listener_start_status("NFS")'
)
nfs_export_write = nfs_start.index("write_nfsd_exports()")
assert nfs_authorization < nfs_export_write
assert "if(authorization_status!=0)returnauthorization_status;" in nfs_start

restore_policy = body(POLICY, "firewall_startup_policy_remote_listener_restore_required(")
assert "restart_pending != 0" in restore_policy
assert "runtime_start_allowed == 1" in restore_policy

assert "static int vpn_server_runtime_restart_pending;" in SERVICES
runtime_setter = body(
    SERVICES, "services_set_vpn_server_runtime_start_allowed(int allow_vpn_server_start)"
)
assert "vpn_server_boot_start_allowed != 1" in runtime_setter
assert "return publish_errno;" in runtime_setter
assert "return 0;" in runtime_setter
assert "vpn_server_runtime_restart_pending = 0;" in runtime_setter
assert "vpn_server_runtime_restart_pending = 1;" in runtime_setter
assert "if (vpn_server_boot_start_allowed == 1)" in runtime_setter

runtime_refresh = body(
    SERVICES, "services_refresh_protected_listeners_runtime_policy("
)
refresh_compact = compact(runtime_refresh)
restore_gate = refresh_compact.index(
    "firewall_startup_policy_remote_listener_restore_required("
)
restore_vpn = refresh_compact.index("vpn_restore_start_status=start_vpn_server();")
restore_record = refresh_compact.index(
    "rc_service_start_record_first_failure(", restore_vpn
)
assert restore_gate < restore_vpn < restore_record
assert "wireguard_restore_start_status=start_wireguard();" in refresh_compact
assert "if(remote_restore_status==0)vpn_server_runtime_restart_pending=0;" in refresh_compact
assert refresh_compact.index("services_set_vpn_server_runtime_start_allowed(allow_remote_listeners)") < refresh_compact.index("firewall_startup_policy_remote_listener_effective_allow(")
assert refresh_compact.index("firewall_startup_policy_remote_listener_effective_allow(") < refresh_compact.index("services_stop_remote_listeners_on_revoke(remote_runtime_start_allowed)")
assert "if (remote_authorization_status != 0)" in runtime_refresh
assert "rc_service_lifecycle_restore_errno(" in runtime_refresh
assert "retry remains pending" in runtime_refresh
assert "test_remote_listener_runtime_recovery_restarts_only_after_grant" in (
    (RC / "tests/firewall_startup_policy.c").read_text()
)

# A runtime revoke stops VLMCSD. A later verified grant must restore it only
# after the mode state and all listener-group containment gates are promoted.
protected_restore_policy = compact(
    body(POLICY, "firewall_startup_policy_protected_listener_restore_required(")
)
assert "restart_pending!=0" in protected_restore_policy
assert "runtime_start_allowed==1" in protected_restore_policy
assert "listener_groups_contained==1" in protected_restore_policy
protected_restore_pending_policy = compact(
    body(POLICY, "firewall_startup_policy_protected_listener_restore_pending_after_attempt(")
)
assert "restart_pending!=0" in protected_restore_pending_policy
assert "start_status!=0||dns_refresh_status!=0" in protected_restore_pending_policy

assert "static int vlmcsd_runtime_restart_pending;" in SERVICES
revoke_latch = refresh_compact.index(
    "vlmcsd_runtime_restart_pending=firewall_startup_policy_protected_listener_restore_pending_after_revoke("
)
protected_stop = refresh_compact.index(
    "stop_status=services_stop_protected_listeners_on_revoke(allow_listeners);"
)
mode_promote = refresh_compact.index("protected_listeners_runtime_mode_state=")
local_restore_gate = refresh_compact.index(
    "firewall_startup_policy_protected_listener_restore_required("
)
local_restore_start = refresh_compact.index("vlmcsd_restore_start_status=start_vlmcsd();")
local_dns_refresh = refresh_compact.index("vlmcsd_dns_refresh_status=restart_dhcpd();", local_restore_start)
pending_update = refresh_compact.index(
    "vlmcsd_runtime_restart_pending=firewall_startup_policy_protected_listener_restore_pending_after_attempt("
)
assert revoke_latch < protected_stop < mode_promote < local_restore_gate < local_restore_start < local_dns_refresh < pending_update
assert "if(vlmcsd_restore_start_status!=0)logmessage(" in refresh_compact
assert "if(vlmcsd_dns_refresh_status!=0)logmessage(" in refresh_compact
assert "vlmcsd_restore_start_status" in refresh_compact[
    refresh_compact.index("if(remote_authorization_status!=0)"):
]
assert "vlmcsd_dns_refresh_status" in refresh_compact[
    refresh_compact.index("returnrc_first_service_start_status("):
]
assert "test_protected_listener_restore_latch_records_boot_and_runtime_denials" in startup_test
assert "test_protected_listener_restore_latch_records_boot_and_runtime_denials();" in startup_test
assert "test_protected_listener_runtime_recovery_requires_grant_and_containment" in startup_test
assert "test_protected_listener_restore_retries_until_start_and_dns_converge" in startup_test
assert "test_protected_listener_runtime_recovery_requires_grant_and_containment();" in startup_test
assert "test_protected_listener_restore_retries_until_start_and_dns_converge();" in startup_test

print("Remote and protected local listener runtime firewall/AP revocation, recovery and WAN-mode transition contract: PASS")
