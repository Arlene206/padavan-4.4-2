#!/usr/bin/env python3
"""Verify MiniUPnP lifecycle serialization and fail-closed startup ordering."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
SERVICES = (RC / "services_ex.c").read_text()
NET = (RC / "net.c").read_text()
LOCK = (RC / "miniupnpd_lifecycle_lock.h").read_text()
RETRY = (RC / "lifecycle_lock_retry_policy.h").read_text()
INADYN_LOCK = (RC / "inadyn_lifecycle_lock.h").read_text()
DNSMASQ_LOCK = (RC / "dnsmasq_lifecycle_lock.h").read_text()
VPN_SERVER_LOCK = (RC / "vpn_server_lifecycle_lock.h").read_text()
RC_H = (RC / "rc.h").read_text()
DAEMON_POLICY = (RC / "miniupnpd_daemon_policy.h").read_text()
DETACHED_POLICY = (RC / "detached_daemon_start_policy.h").read_text()
DETACHED_TEST = (RC / "tests/detached_daemon_start_policy.c").read_text()
DAEMON_TEST = (RC / "tests/miniupnpd_daemon_policy_test.c").read_text()
UPNP_RESTART_POLICY = (RC / "upnp_restart_policy.h").read_text()
WANIF_POLICY = (RC / "miniupnpd_wanif_change_policy.h").read_text()
WANIF_TEST = (RC / "tests/miniupnpd_wanif_change_policy.c").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


def compact(source: str) -> str:
    return " ".join(source.split())


assert '#include "miniupnpd_lifecycle_lock.h"' in SERVICES
assert "MINIUPNPD_LIFECYCLE_LOCK_FILE" in LOCK
assert "O_NOFOLLOW | O_CLOEXEC" in LOCK
assert "st.st_nlink != 1" in LOCK
assert "(st.st_mode & 077) != 0" in LOCK
assert "F_SETLK" in LOCK and "errno = EBUSY" in LOCK
assert "RC_LIFECYCLE_LOCK_MAX_INTERRUPTS 8U" in RETRY
retry_policy = body(RETRY, "rc_lifecycle_lock_retry_interrupted(unsigned int *interruptions)")
assert "if (!interruptions)" in retry_policy
assert "*interruptions >= RC_LIFECYCLE_LOCK_MAX_INTERRUPTS" in retry_policy
assert "++*interruptions;" in retry_policy
wait_header = (RC / "service_wait_policy.h").read_text()
wait_body = body(wait_header, "service_wait_seconds_with(unsigned int seconds")
assert "while (seconds > 0)" in wait_body
assert "if (remaining > seconds)" in wait_body
assert "seconds = remaining;" in wait_body
assert '#include "service_wait_policy.h"' in LOCK
lock_acquire = body(LOCK, "miniupnpd_lifecycle_lock_acquire_path(const char *path")
assert "unsigned int interruptions = 0;" in lock_acquire
assert "rc_lifecycle_lock_retry_interrupted(&interruptions)" in lock_acquire
assert lock_acquire.index("if (errno == EINTR)") < lock_acquire.index(
    "rc_lifecycle_lock_retry_interrupted(&interruptions)"
) < lock_acquire.index("attempt++")
assert "interruptions = 0;" in lock_acquire
assert "service_wait_seconds(1)" in lock_acquire
lock_release = body(LOCK, "miniupnpd_lifecycle_lock_release(int fd)")
assert "rc_lifecycle_lock_retry_interrupted(&interruptions)" in lock_release
for source, signature in (
    (INADYN_LOCK, "inadyn_lifecycle_lock_release(int fd)"),
    (DNSMASQ_LOCK, "dnsmasq_lifecycle_lock_release(int fd)"),
    (VPN_SERVER_LOCK, "vpn_server_lifecycle_lock_release(int fd)"),
):
    assert '#include "lifecycle_lock_retry_policy.h"' in source
    release_body = body(source, signature)
    assert "unsigned int interruptions = 0;" in release_body
    assert "rc_lifecycle_lock_retry_interrupted(&interruptions)" in release_body

# EINTR must preserve the configured contention wait; never burn retries instantly.
inadyn_acquire = body(INADYN_LOCK, "inadyn_lifecycle_lock_acquire_path(const char *path")
assert "service_wait_seconds(1)" in inadyn_acquire
assert "if (!interrupted && service_wait_seconds(1) != 0)" not in inadyn_acquire
dnsmasq_acquire = body(DNSMASQ_LOCK, "dnsmasq_lifecycle_lock_acquire_path(const char *path")
assert "service_wait_seconds(1)" in dnsmasq_acquire
assert "sleep(1)" not in dnsmasq_acquire
vpn_acquire = body(VPN_SERVER_LOCK, "vpn_server_lifecycle_lock_acquire_path(const char *path")
assert "service_wait_seconds(1)" in vpn_acquire
assert "sleep(1)" not in vpn_acquire

start_wait = body(SERVICES, "service_start_wait_one_second(const char *service_name")
assert "service_wait_seconds(1)" in start_wait
mini_confirm = body(SERVICES, "miniupnpd_confirm_started(int launch_status)")
assert "int wait_status;" in mini_confirm
assert "wait_status = service_start_wait_one_second(\"miniupnpd\")" in mini_confirm
for signature, label in (
    ("dnsmasq_confirm_started(int launch_status)", '"DNSMasq"'),
    ("miniupnpd_confirm_started(int launch_status)", '"miniupnpd"'),
    ("inadyn_confirm_started(int launch_status)", '"Inadyn"'),
):
    confirm = body(SERVICES, signature)
    assert label in confirm
    assert "sleep(1)" not in confirm
test_source = (RC / "tests/miniupnpd_lifecycle_lock.c").read_text()
assert "test_interrupted_lock_retries_are_bounded" in test_source
assert "RC_LIFECYCLE_LOCK_MAX_INTERRUPTS" in test_source
assert "fixture.remaining[0] = 3" in test_source
assert "fixture.requested[2] == 1" in test_source
assert "test_interrupted_service_wait_retries_remaining_time" in test_source
assert "unlink(" not in LOCK, "the stable lock inode must never be unlinked"

finish = body(SERVICES, "miniupnpd_lifecycle_lock_finish(int lock_fd")
finish_compact = compact(finish)
assert "int saved_errno = miniupnpd_operation_errno(operation_status, errno);" in finish
assert "miniupnpd_lifecycle_lock_release(lock_fd) == 0" in finish
assert "miniupnpd_operation_errno" in DAEMON_POLICY
assert "miniupnpd_test_lifecycle_status_preserves_errno();" in DAEMON_TEST
assert "lock_errno = errno ? errno : EIO;" in finish
assert "if (operation_status != 0)" in finish
assert "errno = saved_errno;" in finish
assert "return operation_status;" in finish
assert "errno = lock_errno;" in finish
assert "return lock_errno;" in finish
operation_error = finish_compact.index("if (operation_status != 0)")
assert operation_error < finish_compact.index(
    "errno = saved_errno;", operation_error
) < finish_compact.index(
    "return operation_status;", operation_error
) < finish_compact.index("errno = lock_errno;", operation_error) < finish_compact.index(
    "return lock_errno;", operation_error
)

for public, internal, operation in (
    ("start_upnp(void)", "start_upnp_locked()", "start"),
    ("stop_upnp(void)", "stop_upnp_locked()", "stop"),
    ("check_upnp_wanif_changed(char *wan_ifname)", "check_upnp_wanif_changed_locked(wan_ifname)", "WAN check"),
):
    entry = body(SERVICES, "int\n" + public)
    assert entry.index("miniupnpd_lifecycle_lock_acquire()") < entry.index(internal)
    assert entry.index(internal) < entry.index("miniupnpd_lifecycle_lock_finish(")
    assert f'"{operation}"' in entry

update_entry = body(SERVICES, "update_upnp_with_start_policy(int allow_start)")
assert update_entry.index("miniupnpd_lifecycle_lock_acquire()") < update_entry.index(
    "update_upnp_locked(allow_start)"
)
assert update_entry.index("update_upnp_locked(allow_start)") < update_entry.index(
    "miniupnpd_lifecycle_lock_finish("
)
assert '"update"' in update_entry and '"no-start update"' in update_entry
for wrapper_signature in ("update_upnp(void)", "update_upnp_no_start(void)"):
    wrapper = body(SERVICES, "int\n" + wrapper_signature)
    assert "update_upnp_with_start_policy(" in wrapper

restart_callback = compact(body(SERVICES, "restart_firewall_locked(void)"))
assert "restart_firewall_rules(&router_mode)" in restart_callback
assert "rc_upnp_restart_after_firewall_locked(" in restart_callback
assert "start_upnp_locked" in restart_callback
for nested_lock_api in (
    "miniupnpd_lifecycle_lock_acquire(",
    "update_upnp(",
    "update_upnp_no_start(",
    "restart_firewall(",
):
    assert nested_lock_api not in restart_callback

preflight = compact(body(SERVICES, "miniupnpd_restart_preflight_locked(void)"))
assert "miniupnpd_read_stop_policy(&should_stop)" in preflight
assert "if (should_stop)" in preflight
assert "miniupnpd_process_presence(&scan_error)" in preflight
assert "PROCESS_PRESENCE_ABSENT" in preflight
assert "PROCESS_PRESENCE_RUNNING" in preflight
assert 'miniupnpd_lan_live_identity_status("restart")' in preflight
live_identity = compact(
    body(SERVICES, "miniupnpd_lan_live_identity_status(const char *operation)")
)
assert "miniupnpd_lan_startup_readiness_status(operation)" in live_identity
assert "miniupnpd_lan_identity_snapshot(" in live_identity
assert "miniupnpd_lan_hwaddr_status(lan_hwaddr, lan_mac)" in live_identity
assert "ipv4_netmask_is_contiguous(lan_mask)" in live_identity
assert "miniupnpd_lan_interface_check_live(lan_ifname, lan_addr)" in live_identity
assert "miniupnpd_lan_interface_status_error(lan_status)" in live_identity
assert live_identity.index("miniupnpd_lan_identity_snapshot(") < live_identity.index("miniupnpd_lan_hwaddr_status(") < live_identity.index("miniupnpd_lan_interface_check_live(")
assert live_identity.rindex("miniupnpd_lan_startup_readiness_status(operation)") > live_identity.index("miniupnpd_lan_interface_check_live(")
assert "miniupnpd_copy_nvram_value(" not in SERVICES
identity_snapshot = compact(body(SERVICES, "miniupnpd_lan_identity_snapshot("))
assert "miniupnpd_lan_identity_snapshot_with(" in identity_snapshot
assert "nvram_transaction_begin" in SERVICES
assert "nvram_transaction_get" in SERVICES
assert "nvram_transaction_end" in SERVICES
assert "test_miniupnpd_lan_identity_snapshot_transaction();" in DAEMON_TEST
preflight_policy = body(UPNP_RESTART_POLICY, "rc_upnp_restart_run_with_preflight(")
assert "status = preflight();" in preflight_policy
assert preflight_policy.index("status = preflight();") < preflight_policy.index("return rc_upnp_restart_run(stop, restart_firewall);")

restart = body(SERVICES, "int\nrestart_upnp(void)")
restart_dispatch = "rc_upnp_restart_run_with_preflight( miniupnpd_restart_preflight_locked, stop_upnp_locked, restart_firewall_locked)"
assert restart.index("miniupnpd_lifecycle_lock_acquire()") < restart.index(
    "rc_upnp_restart_run_with_preflight("
)
assert restart_dispatch in compact(restart)
assert restart.index("rc_upnp_restart_run_with_preflight(") < restart.index(
    'miniupnpd_lifecycle_lock_finish(lock_fd, ret, "restart")'
)
assert "MiniUPnP restart sequence did not complete (status=%d)" in restart
firewall_rules = compact(body(NET, "restart_firewall_rules(int *router_mode)"))
assert "if (!router_mode)" in firewall_rules
assert "*router_mode = 0;" in firewall_rules
assert "get_ap_mode_status(&is_ap_mode)" in firewall_rules
assert "if (is_ap_mode)" in firewall_rules
assert "*router_mode = 1;" in firewall_rules
assert "start_firewall_ex()" in firewall_rules
firewall_wrapper = compact(body(NET, "restart_firewall(void)"))
assert "return restart_firewall_with_upnp_lifecycle_lock();" in firewall_wrapper

guarded_firewall_restart = compact(
    body(
        SERVICES,
        "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)",
    )
)
assert "if (firewall_rules_status_out)" in guarded_firewall_restart
assert "*firewall_rules_status_out = preflight_status;" in guarded_firewall_restart
assert "*firewall_rules_status_out = firewall_status;" in guarded_firewall_restart
assert "miniupnpd_lifecycle_lock_acquire()" in guarded_firewall_restart
assert "mode_status = get_ap_mode_status(&is_ap_mode);" in guarded_firewall_restart
assert "rc_upnp_firewall_restart_router_mode_status( mode_status, is_ap_mode, &router_mode)" in guarded_firewall_restart
assert "if (mode_status != 0 || !router_mode)" in guarded_firewall_restart
assert '"cannot verify AP/router mode during UPnP firewall restart' in guarded_firewall_restart
assert "miniupnpd_process_presence(&scan_error)" in guarded_firewall_restart
assert "miniupnpd_firewall_restart_preflight_status(" in guarded_firewall_restart
assert "restart_firewall_rules(&router_mode)" in guarded_firewall_restart
assert "rc_upnp_firewall_restart_stop_if_not_router_mode( router_mode, stop_upnp_locked)" in guarded_firewall_restart
assert "if (!router_mode)" in guarded_firewall_restart
assert "update_upnp_locked(1)" in guarded_firewall_restart
assert "update_upnp_locked(0)" in guarded_firewall_restart
assert "vpn_revoke_status = services_set_vpn_server_runtime_start_allowed(0);" in guarded_firewall_restart
assert "vpn_grant_status = services_set_vpn_server_runtime_start_allowed(" in guarded_firewall_restart
assert "status = rc_first_service_start_status( vpn_revoke_status," in guarded_firewall_restart
assert "if (vpn_revoke_status != 0) errno = vpn_revoke_errno;" in guarded_firewall_restart
assert "else if (firewall_status != 0) errno = firewall_errno;" in guarded_firewall_restart
assert "else if (vpn_grant_status != 0) errno = vpn_grant_errno;" in guarded_firewall_restart
assert "errno = saved_errno;" in guarded_firewall_restart
assert 'return miniupnpd_lifecycle_lock_finish( lock_fd, status, "firewall restart");' in guarded_firewall_restart
assert (
    guarded_firewall_restart.index("miniupnpd_lifecycle_lock_acquire()")
    < guarded_firewall_restart.index("mode_status = get_ap_mode_status(&is_ap_mode);")
    < guarded_firewall_restart.index("rc_upnp_firewall_restart_stop_if_not_router_mode(")
    < guarded_firewall_restart.index("miniupnpd_process_presence(&scan_error)")
    < guarded_firewall_restart.index("miniupnpd_firewall_restart_preflight_status(")
    < guarded_firewall_restart.index("restart_firewall_rules(&router_mode)")
    < guarded_firewall_restart.rindex("rc_upnp_firewall_restart_stop_if_not_router_mode(")
    < guarded_firewall_restart.index("update_upnp_locked(")
    < guarded_firewall_restart.rindex("miniupnpd_lifecycle_lock_finish(")
)

start = compact(body(SERVICES, "start_upnp_locked(void)"))
assert "miniupnpd_process_presence(&scan_error)" in start
assert "miniupnpd_config_publish(" in start
assert "miniupnpd launch aborted: daemon appeared during configuration" in start
assert start.index("miniupnpd_config_publish(") < start.index(
    "miniupnpd launch aborted: daemon appeared during configuration"
) < start.index('eval("/usr/bin/miniupnpd")')
assert start.count("miniupnpd_process_presence(&scan_error)") >= 2
assert "miniupnpd_confirm_started(launch_status)" in start
assert "if (start_status != 0)" in start
assert "launch_errno = errno;" in start
assert "start_errno = launch_status != 0 ?" in start
assert "rc_service_eval_failure_errno(launch_status, launch_errno)" in start
assert "rc_service_start_failure_errno(start_status, errno)" in start
assert "(start_status > 0 ? start_status : EIO)" not in start
assert "errno = 0;" in start
assert start.rindex("errno = 0;") < start.index('eval("/usr/bin/miniupnpd")')
rollback = start.index("detached_daemon_start_rollback_with_grace_ops(")
rollback_stop = body(SERVICES, "miniupnpd_rollback_stop(void *context)")
rollback_scan = body(SERVICES, "miniupnpd_rollback_scan(void *context, int *scan_error)")
rollback_wait = body(SERVICES, "miniupnpd_rollback_wait(void *context, unsigned int seconds)")
assert "return stop_upnp_locked();" in rollback_stop
assert "return miniupnpd_process_presence(scan_error);" in rollback_scan
assert "service_wait_seconds(seconds)" in rollback_wait
assert "wait_errno = errno > 0 ? errno : EIO;" in rollback_wait
assert "errno = wait_errno;" in rollback_wait
assert "start_errno, start_errno, miniupnpd_rollback_stop," in start[rollback:]
assert "miniupnpd_rollback_scan, miniupnpd_rollback_wait," in start[rollback:]
assert "NULL, 1U, 3U," in start[rollback:]
assert "rollback_status = stop_upnp_locked()" not in start
assert "rollback_presence = miniupnpd_process_presence(&rollback_scan_error)" not in start
assert "miniupnpd_failed_start_may_leave_daemon(rollback_presence)" in start
assert "errno = start_errno;" in start
assert "ret = start_errno;" in start
assert start.index("miniupnpd_confirm_started(launch_status)") < rollback
assert rollback < start.index("miniupnpd_failed_start_may_leave_daemon(rollback_presence)") < start.index("errno = start_errno;")
assert "detached_daemon_start_rollback_with_grace_ops(" in DETACHED_POLICY
for case in (
    "test_late_child_after_initial_rollback_is_stopped",
    "test_rollback_grace_requires_absence_to_remain_stable",
    "test_rollback_grace_unknown_or_wait_error_never_confirms_absence",
    "test_rollback_initial_unknown_then_absent_remains_unknown",
):
    assert case in DETACHED_TEST, case
assert "miniupnpd_failed_start_may_leave_daemon(enum process_presence state)" in DAEMON_POLICY
assert "return state != PROCESS_PRESENCE_ABSENT;" in DAEMON_POLICY
assert "miniupnpd_test_failed_start_rollback_policy" in DAEMON_TEST

stop = body(SERVICES, "static int\nstop_upnp_locked(void)")
stop_compact = "".join(stop.split())
assert "errno=0;command_status=kill_services(svcs,3,1);command_errno=errno;" in stop_compact
assert "ret=command_status;" in stop_compact
assert "failure_errno=miniupnpd_operation_errno(command_status,command_errno);" in stop_compact
assert "failure_errno=miniupnpd_operation_errno(ret,errno);" in stop_compact
assert "errno=failure_errno;" in stop_compact
assert stop.index("kill_services(svcs, 3, 1)") < stop.index(
    "miniupnpd_process_presence(&scan_error)"
)
assert stop.index("errno = failure_errno;") > stop.index("logmessage(")
check = body(SERVICES, "check_upnp_wanif_changed_locked(char *wan_ifname)")
assert "get_wan_unit_value_copy_status(" in check
assert '"ifname_t"' in check
assert "wan_ifname_copy(" in check
assert "miniupnpd_wanif_change_decide(" in check
assert "if (should_stop)" in check
assert "keeping daemon active" in check
assert 'get_wan_unit_value(0, "ifname_t")' not in check
assert check.index("get_wan_unit_value_copy_status(") < check.index("if (should_stop)")
assert "if (read_status != 0)" in WANIF_POLICY
assert "*should_stop = 0;" in WANIF_POLICY
assert "requested[0] == '\\0'" in WANIF_POLICY
assert "active[0] == '\\0'" in WANIF_POLICY
for token in ("test_backend_error_never_requests_stop",
              "test_missing_or_invalid_identity_never_requests_stop",
              "test_only_verified_difference_requests_stop",
              "test_missing_output_is_rejected"):
    assert token in WANIF_TEST

update = body(SERVICES, "update_upnp_locked(int allow_start)")
assert "miniupnpd_action_for_presence(state, allow_start)" in update
assert "if (action == MINIUPNPD_DAEMON_SKIP)" in update
assert "if (action == MINIUPNPD_DAEMON_START)" in update
assert update.index("MINIUPNPD_DAEMON_SKIP") < update.index("MINIUPNPD_DAEMON_START")
assert "return start_upnp_locked();" in update
assert "return stop_upnp_locked();" in update
for public_call in ("start_upnp()", "stop_upnp()", "check_upnp_wanif_changed(", "update_upnp()"):
    assert public_call not in update, f"nested public lifecycle lock call: {public_call}"

for declaration in (
    "int start_upnp(void);", "int stop_upnp(void);",
    "int check_upnp_wanif_changed(char *wan_ifname);",
    "int update_upnp(void);", "int update_upnp_no_start(void);",
    "int restart_upnp(void);",
):
    assert declaration in RC_H

# A lock-acquisition error is returned as a positive status, but callers
# also capture errno for first-error aggregation. logmessage() can clobber
# errno, so every public lifecycle boundary must restore the saved lock error.
lock_failure_restore = body(
    DAEMON_POLICY, "miniupnpd_lock_failure_restore_errno(int saved_errno)"
)
assert "if (saved_errno <= 0)" in lock_failure_restore
assert "saved_errno = EIO;" in lock_failure_restore
assert "errno = saved_errno;" in lock_failure_restore
assert "return saved_errno;" in lock_failure_restore

for public_signature, diagnostic in (
    ("start_upnp(void)", "refusing start (errno=%d)"),
    ("stop_upnp(void)", "refusing stop (errno=%d)"),
    ("check_upnp_wanif_changed(char *wan_ifname)", "refusing WAN check (errno=%d)"),
    ("restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)", "refusing firewall restart (errno=%d)"),
    ("update_upnp_with_start_policy(int allow_start)", "refusing update (errno=%d)"),
    ("restart_upnp(void)", "refusing restart (errno=%d)"),
):
    # compact() collapses whitespace instead of removing it; use a token-only
    # representation here so the exact lock branch and C expressions match.
    public = "".join(body(SERVICES, public_signature).split())
    diagnostic_compact = "".join(diagnostic.split())
    lock_branch = public[public.index("if(lock_fd<0)"):]
    capture = lock_branch.index("lock_errno=errno>0?errno:EIO;")
    diagnostic_at = lock_branch.index(diagnostic_compact)
    restore = lock_branch.index("returnminiupnpd_lock_failure_restore_errno(lock_errno);")
    assert capture < diagnostic_at < restore
    if "firewall_rules_status_out" in public_signature:
        output = lock_branch.index("*firewall_rules_status_out=lock_errno;")
        assert diagnostic_at < output < restore

print("MiniUPnP cross-process lifecycle lock and startup/stop ordering contract: PASS")
