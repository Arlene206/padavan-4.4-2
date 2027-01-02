#!/usr/bin/env python3
"""Source and lifecycle contracts for deferred iNIC health-monitor signals."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text()


def function_body(source, signature):
    start = 0
    while True:
        start = source.find(signature, start)
        if start < 0:
            raise AssertionError("missing function: " + signature)
        signature_end = start + len(signature)
        brace = source.find("{", signature_end)
        search_end = brace if brace >= 0 else len(source)
        semicolon = source.find(";", signature_end, search_end)
        if semicolon >= 0:
            start = signature_end
            continue
        if brace < 0:
            raise AssertionError("missing function body: " + signature)
        break
    depth = 0
    pos = brace
    state = "code"
    while pos < len(source):
        ch = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and nxt == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


source = read("trunk/user/rc/src/inicd.c")
policy = read("trunk/user/rc/src/inicd_signal_policy.h")
start_policy = read("trunk/user/rc/src/inicd_start_policy.h")
start_test = read("trunk/user/rc/src/tests/inicd_start_policy.c")
service_status_test = read("trunk/user/rc/src/tests/service_start_status.c")
lock_header = read("trunk/user/rc/src/inicd_lifecycle_lock.h")
lock_test = read("trunk/user/rc/src/tests/inicd_lifecycle_lock.c")
test = read("trunk/user/rc/src/tests/inicd_signal_policy.c")
schedule_policy = read("trunk/user/rc/src/wireless_guest_schedule_policy.h")
schedule_test = read("trunk/user/rc/src/tests/wireless_guest_schedule_policy.c")
wifi = read("trunk/user/rc/src/net_wifi.c")
mtk_switch = read("trunk/user/rc/src/switch_mtk_esw.c")
mtk_inic_policy = read("trunk/user/rc/src/inic_switch_backend_policy.h")
mtk_inic_test = read("trunk/user/rc/src/tests/inic_switch_backend_policy.c")
rc = read("trunk/user/rc/src/rc.c")
rc_header = read("trunk/user/rc/src/rc.h")
pidfile_header = read("trunk/user/shared/src/process_pidfile.h")
src_makefile = read("trunk/user/rc/src/Makefile")
package_makefile = read("trunk/user/rc/Makefile")
workflow = read(".github/workflows/inicd-signal-stability.yml")

handler = function_body(source, "catch_sig_inicd(int sig)")
assert "inicd_record_signal(&pending_events, sig)" in handler
for forbidden in (
    "check_inic_mii_rebooted(", "doSystem(", "logmessage(",
    "inicd_alarmtimer(", "remove(", "exit(",
):
    assert forbidden not in handler, forbidden

inicd_start = function_body(source, "start_inicd_unlocked(void)")
inicd_launch = inicd_start.index('launch_status = eval("/sbin/inicd")')
inicd_errno_clear = inicd_start.rfind("errno = 0;", 0, inicd_launch)
inicd_errno_capture = inicd_start.index("launch_errno = errno;", inicd_launch)
inicd_failure_gate = inicd_start.index("if (launch_status != 0)", inicd_errno_capture)
inicd_errno_normalize = inicd_start.index(
    "status = rc_service_eval_failure_errno(launch_status, launch_errno);",
    inicd_failure_gate,
)
inicd_failure_return = inicd_start.index("return status;", inicd_errno_normalize)
assert inicd_errno_clear >= 0
assert (
    inicd_errno_clear < inicd_launch < inicd_errno_capture
    < inicd_failure_gate < inicd_errno_normalize < inicd_failure_return
)
assert "return launch_status;" not in inicd_start[inicd_failure_gate:inicd_failure_return]
assert "test_eval_child_exit_status_is_not_errno" in service_status_test

main = function_body(source, "inicd_main(int argc, char *argv[])")
block = main.index("sigprocmask(SIG_BLOCK, &managed_signals, &previous_mask)")
install_alarm = main.index("sigaction(SIGALRM, &sa, NULL)")
install_term = main.index("sigaction(SIGTERM, &sa, NULL)")
assert block < install_alarm < install_term
assert "sa.sa_mask = managed_signals" in main
assert "sigdelset(&wait_mask, SIGALRM)" in main
assert "sigdelset(&wait_mask, SIGTERM)" in main
assert "sigsuspend(&wait_mask)" in main
assert "pause()" not in main
ignore_actions = main.index("if (sigaction(SIGPIPE, &sa, NULL) < 0")
daemon_start = main.index("if (daemon(0, 0) < 0)")
assert ignore_actions < daemon_start
for signum in ("SIGPIPE", "SIGHUP", "SIGUSR1", "SIGUSR2"):
    assert f"sigaction({signum}, &sa, NULL)" in main[ignore_actions:daemon_start]
assert "inicd_signal_action_error(-1, errno)" in main[ignore_actions:daemon_start]
assert "(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);" in main[ignore_actions:daemon_start]
assert "Failed to install auxiliary signal dispositions" in main[ignore_actions:daemon_start]
take = main.index("inicd_take_pending_events(&pending_events)")
pending = main.index("sigpending(&pending_signals)")
pending_stop = main.index("sigismember(&pending_signals, SIGTERM)")
stop = main.index("inicd_event_should_stop(events)")
poll = main.index("if (events & INICD_EVENT_POLL)")
callback = main.index("poll_status = check_inic_mii_rebooted();")
poll_error = main.index("if (poll_status != 0)", callback)
poll_log = main.index('"iNIC health check incomplete (status=%d); retrying at next poll"', poll_error)
assert take < pending < pending_stop < stop < poll < callback < poll_error < poll_log
assert "int poll_status;" in main
assert "events == 0" in main
retry_wait = main.index("if (events == 0 &&", poll_error)
assert poll_log < retry_wait
assert "break;" not in main[poll_error:retry_wait]
timer_start = main.index("timer_status = inicd_alarmtimer(INICD_POLL_INTERVAL)")
timer_failure = main.index("if (timer_status < 0)", timer_start)
publish_pidfile = main.index('process_pidfile_write(INICD_PID_FILE, "inicd")')
publish_failure = main.index('if (process_pidfile_write(INICD_PID_FILE, "inicd") != 0)')
assert timer_start < timer_failure < publish_failure
assert "Failed to publish identity PID file" in main[publish_failure:]
assert "inicd_cleanup();" in main[publish_failure:publish_failure + 500]

start_wrapper = function_body(source, "start_inicd(void)")
start_lock_acquire = start_wrapper.index("lock_fd = inicd_lifecycle_lock_acquire();")
start_operation = start_wrapper.index("status = start_inicd_unlocked();")
start_lock_release = start_wrapper.index("inicd_lifecycle_lock_release(lock_fd)")
assert start_lock_acquire < start_operation < start_lock_release
assert "Startup refused: cannot acquire lifecycle lock" in start_wrapper
assert "cannot release lifecycle lock" in start_wrapper
start = function_body(source, "start_inicd_unlocked(void)")
inventory_retry_loop = start.index("for (inventory_attempt = 0;")
inventory = start.index('process_inventory_scan("inicd", &snapshot)', inventory_retry_loop)
inventory_wait = start.index("service_wait_seconds(INICD_START_RETRY_WAIT_SECONDS)", inventory_retry_loop)
unknown_gate = start.index("if (presence == PROCESS_PRESENCE_UNKNOWN)", inventory_wait)
existing_gate = start.index("if (presence == PROCESS_PRESENCE_RUNNING)", unknown_gate)
absent_gate = start.index("if (!inicd_start_presence_allows_launch(presence))", existing_gate)
launch = start.index('launch_status = eval("/sbin/inicd")')
probe = start.index("for (attempt = 0; attempt < INICD_START_PROBE_ATTEMPTS", launch)
read_identity = start.index("process_pidfile_read_identity(", probe)
ready = start.index("if (status == 0)", read_identity)
retry_decision = start.index(
    "if (!inicd_start_should_retry(presence, saved_errno, attempt))", ready)
timeout = start.index("errno = ETIMEDOUT;", probe)
assert inventory_retry_loop < inventory < inventory_wait < unknown_gate < existing_gate < absent_gate < launch < probe < read_identity < ready < retry_decision < timeout
assert "process_snapshot_release(&snapshot)" in start
assert "process_count != 1" in start
assert "service_wait_seconds(INICD_START_RETRY_WAIT_SECONDS)" in start
assert "INICD_START_RETRY_WAIT_SECONDS" in start_policy
assert "inventory_attempt" in start[inventory_retry_loop:unknown_gate]
assert "Startup inventory retry wait failed" in start[inventory_retry_loop:unknown_gate]
assert "return status;" in start[unknown_gate:launch]
assert "saved_errno" in start[retry_decision:timeout]
assert "presence != PROCESS_PRESENCE_ABSENT" in start[retry_decision:timeout]
for token in ("PROCESS_PRESENCE_RUNNING", "PROCESS_PRESENCE_ABSENT", "PROCESS_PRESENCE_UNKNOWN"):
    assert token in start_test
for token in ("inicd_start_presence_status", "inicd_start_should_retry",
              "iNIC detached-daemon readiness policy: PASS"):
    assert token in start_test
assert "inicd_start_presence_status" in start_policy
assert "inicd_start_should_retry" in start_policy
assert "inicd_start_presence_allows_launch" in start_policy
assert "inicd_start_presence_allows_launch(PROCESS_PRESENCE_ABSENT)" in start_test
assert main.index("inicd_cleanup();", main.index("for (;;)")) > callback
assert "if (timer_status < 0)" in main

cleanup = function_body(source, "inicd_cleanup(void)")
assert "inicd_alarmtimer(0)" in cleanup
assert "remove(INICD_PID_FILE)" not in cleanup
assert "replacement daemon may already have atomically published a newer one" in source

stop_wrapper = function_body(source, "stop_inicd(void)")
stop_lock_acquire = stop_wrapper.index("lock_fd = inicd_lifecycle_lock_acquire();")
stop_operation = stop_wrapper.index("status = stop_inicd_unlocked();")
stop_lock_release = stop_wrapper.index("inicd_lifecycle_lock_release(lock_fd)")
assert stop_lock_acquire < stop_operation < stop_lock_release
assert "Stop refused: cannot acquire lifecycle lock" in stop_wrapper
assert "cannot release lifecycle lock" in stop_wrapper
stop_lock_failure = stop_wrapper.index("if (lock_fd < 0)")
stop_lock_errno = stop_wrapper.index("lock_status = errno > 0 ? errno : EIO;", stop_lock_failure)
stop_lock_log = stop_wrapper.index("Stop refused: cannot acquire lifecycle lock", stop_lock_errno)
stop_lock_restore = stop_wrapper.index(
    "rc_service_lifecycle_restore_errno(lock_status);", stop_lock_log
)
stop_lock_return = stop_wrapper.index("return -1;", stop_lock_restore)
stop_release_errno = stop_wrapper.index("release_errno = errno > 0 ? errno : EIO;")
stop_release_gate = stop_wrapper.index("if (status == 0)", stop_release_errno)
stop_release_log = stop_wrapper.index(
    "Stop failed: cannot release lifecycle lock", stop_release_gate
)
stop_release_restore = stop_wrapper.index(
    "rc_service_lifecycle_restore_errno(release_errno);", stop_release_log
)
stop_release_return = stop_wrapper.index("return -1;", stop_release_restore)
assert (
    stop_lock_failure < stop_lock_errno < stop_lock_log
    < stop_lock_restore < stop_lock_return
    < stop_release_errno < stop_release_gate < stop_release_log
    < stop_release_restore < stop_release_return
), "iNIC stop must restore lock-acquire and lock-release errno after logmessage()"
assert '#include "service_start_status.h"' in source
assert "test_stop_error_errno_survives_diagnostics" in lock_test
assert "test_stop_error_errno_survives_diagnostics() == 0" in lock_test
pidfile_stop = function_body(source, "stop_inicd_unlocked(void)")
assert 'char *services[] = { "inicd", NULL };' in pidfile_stop
assert 'const char *pidfiles[] = { INICD_PID_FILE, NULL };' in pidfile_stop
assert 'kill_services_with_pidfiles(services, pidfiles, "inicd", 0, 3, 1)' in pidfile_stop
assert "killall" not in pidfile_stop
lock_acquire = function_body(
    lock_header, "inicd_lifecycle_lock_acquire_path("
)
assert 'lstat("/tmp", &tmp_stat)' in lock_acquire
assert "inicd_lifecycle_lock_tmp_directory_status(" in lock_acquire
assert (
    lock_acquire.index('lstat("/tmp", &tmp_stat)')
    < lock_acquire.index("open(path,")
), "validate /tmp before opening the privileged lock inode"
assert "S_ISDIR(mode)" in lock_header
assert "owner != (uid_t)0" in lock_header
assert "(mode & S_ISVTX) == 0" in lock_header
for token in ("O_NOFOLLOW", "F_SETLK", "st_nlink != 1",
              "st_uid != geteuid()", "st_mode & 077",
              "service_wait_seconds(1)", "rc_lifecycle_lock_retry_interrupted"):
    assert token in lock_header
assert "Keep this inode stable" in lock_header
for token in ("test_rejects_untrusted_tmp_directory_metadata",
              "test_rejects_symlink", "test_rejects_hard_link",
              "test_serializes_processes_and_reports_timeout"):
    assert token in lock_test
assert 'int process_pidfile_write(const char *path, const char *process_name);' in pidfile_header
assert "return -errno;" in function_body(source, "inicd_alarmtimer(unsigned long sec)")

for token in (
    "volatile sig_atomic_t *pending_events",
    "INICD_EVENT_POLL", "INICD_EVENT_STOP",
    "inicd_record_signal", "inicd_take_pending_events",
    "inicd_event_should_stop",
):
    assert token in policy, token
for token in (
    "test_signal_mapping",
    "test_signal_coalescing_and_stop_precedence",
    "test_null_event_storage",
    "iNIC signal deferral policy: PASS",
):
    assert token in test, token

assert '#if defined (USE_RT3352_MII)' in rc
assert '{ "inicd",\t\tinicd_main' in rc
assert '#if defined (USE_RT3352_MII)' in rc_header
assert "int inicd_main(int argc, char *argv[]);" in rc_header
assert "int start_inicd(void);" in rc_header
assert "int stop_inicd(void);" in rc_header
assert "int check_inic_mii_rebooted(void);" in rc_header
assert "OBJS += inicd.o" in src_makefile
assert "$(LN) rc $(ROMFSDIR)/sbin/inicd" in package_makefile
assert "start_inicd()" in function_body(wifi, "start_wifi_ap_rt_internal(int radio_on, int mode_x,")
stop_wifi = function_body(wifi, "stop_wifi_all_rt(void)")
stop_wifi_compact = "".join(stop_wifi.split())
isolate_hardware = stop_wifi_compact.index("operation_status=phy_isolate_inic(1);")
isolate_errno = stop_wifi_compact.index("operation_errno=errno;", isolate_hardware)
isolate_record = stop_wifi_compact.index(
    "wireless_radio_shutdown_record_status(&all_stopped,&first_error,operation_status,operation_errno);",
    isolate_errno,
)
stop_daemon = stop_wifi_compact.index("inicd_status=stop_inicd();", isolate_record)
monitor_errno = stop_wifi_compact.index("operation_errno=errno;", stop_daemon)
monitor_failure = stop_wifi_compact.index("if(inicd_status!=0)", monitor_errno)
monitor_record = stop_wifi_compact.index(
    "wireless_radio_shutdown_record_status(&all_stopped,&first_error,inicd_status,operation_errno);",
    monitor_failure,
)
stop_guest = stop_wifi_compact.index("wireless_guest_rt_ap_rollback(&guest_cleanup)", monitor_record)
guest_status = stop_wifi_compact.index(
    "operation_status=wireless_guest_isolation_status_result(&guest_cleanup);", stop_guest
)
guest_record = stop_wifi_compact.index(
    "wireless_radio_shutdown_record_status(&all_stopped,&first_error,operation_status,0);",
    guest_status,
)
stop_main = stop_wifi_compact.index(
    "wireless_radio_shutdown_interface_record(&all_stopped,&first_error,IFNAME_INIC_MAIN,IFNAME_INIC_MAIN);",
    guest_record,
)
disable_hardware = stop_wifi_compact.index("operation_status=phy_disable_inic(1);", stop_main)
disable_errno = stop_wifi_compact.index("operation_errno=errno;", disable_hardware)
disable_record = stop_wifi_compact.index(
    "wireless_radio_shutdown_record_status(&all_stopped,&first_error,operation_status,operation_errno);",
    disable_errno,
)
assert isolate_hardware < isolate_errno < isolate_record < stop_daemon < monitor_errno
assert monitor_errno < monitor_failure < monitor_record < stop_guest < guest_status < guest_record
assert guest_record < stop_main < disable_hardware < disable_errno < disable_record
assert "wireless_stop_interface(IFNAME_INIC_MAIN" not in stop_wifi

record_helper = function_body(wifi, "wireless_radio_shutdown_record_status(")
record_compact = "".join(record_helper.split())
assert "*all_stopped=wireless_radio_shutdown_status(*all_stopped,status==0);" in record_compact
assert "*first_error=wireless_radio_shutdown_error_status(*first_error,operation_status,operation_errno);" in record_compact
assert "test_shutdown_first_error_is_lossless" in read("trunk/user/rc/src/tests/wireless_radio_policy.c")
assert "wireless_guest_isolation_status_reset(&guest_cleanup);" in stop_wifi
assert "wireless_guest_isolation_status_result(&guest_cleanup)" in stop_wifi
assert "wireless_stop_interface(IFNAME_INIC_GUEST, IFNAME_INIC_GUEST_VLAN)" not in stop_wifi
assert "if (inicd_status != 0)" in stop_wifi[stop_daemon:stop_guest]
assert "return -1;" not in stop_wifi[stop_daemon:stop_guest]
assert "iNIC health monitor did not stop" in stop_wifi[stop_daemon:stop_guest]
assert "int\ncheck_inic_mii_rebooted(void)" in wifi
inic_check = function_body(wifi, "check_inic_mii_rebooted(void)")
radio_read_call = 'api_result = nvram_get_checked("mlme_radio_rt", &radio_value);'
radio_parse_call = "radio_read_status = wireless_radio_nvram_binary_flag_status("
radio_error_gate = "if (radio_read_status != 0)"
disabled_gate = "if (!radio_enabled)"
radio_context_decl = "wireless_inic_radio_context_t radio_context;"
radio_context_set = "radio_context.ifname = IFNAME_INIC_MAIN;"
disable_call = "status = wireless_inic_radio_transition_report_cleanup( 0, &wireless_inic_radio_ops, &radio_context, &radio_cleanup_status);"
disable_error = "if (status != 0)"
disable_return = "return wireless_radio_restart_status(0, status);"
mode_read_call = 'api_result = nvram_get_checked("rt_mode_x", &mode_value);'
mode_parse_call = "mode_read_status = wireless_radio_nvram_int_status("
mode_error_gate = "if (mode_read_status != 0)"
mode_gate = "if (rt_mode_x != 1 && rt_mode_x != 3)"
inic_compact = " ".join(inic_check.split())
assert radio_read_call in inic_compact
assert radio_parse_call in inic_compact
assert radio_error_gate in inic_compact
assert "return radio_read_status;" in inic_check
assert disabled_gate in inic_compact
assert radio_context_decl in inic_check
assert radio_context_set in inic_compact
assert disable_call in inic_compact
assert 'doSystem("iwpriv %s set %s=%d", IFNAME_INIC_MAIN' not in inic_compact
assert "get_mlme_radio_rt()" not in inic_check
assert "get_mode_radio_rt()" not in inic_check
radio_read_pos = inic_compact.index(radio_read_call)
radio_parse_pos = inic_compact.index(radio_parse_call)
radio_error_pos = inic_compact.index(radio_error_gate)
disabled_pos = inic_compact.index(disabled_gate)
context_set_pos = inic_compact.index(radio_context_set)
disable_pos = inic_compact.index(disable_call)
assert radio_read_pos < radio_parse_pos < radio_error_pos < disabled_pos < context_set_pos < disable_pos
assert inic_compact.index("saved_errno = errno;", radio_read_pos) < radio_parse_pos
assert "iNIC radio fail-closed disable incomplete" in inic_check
assert "fail-closed cleanup=%d" in inic_check
assert "&radio_cleanup_status" in inic_compact
assert disable_return in inic_check[disable_pos:]
assert inic_check.index(disable_error, disable_pos) < inic_check.index(disable_return, disable_pos)
radio_policy_test = read("trunk/user/rc/src/tests/wireless_radio_policy.c")
assert "test_inic_radio_disable_isolates_before_power_off_and_publication" in radio_policy_test
assert "test_inic_radio_isolation_failure_still_powers_off_without_publishing" in radio_policy_test
assert mode_read_call in inic_compact
assert mode_parse_call in inic_compact
assert mode_error_gate in inic_compact
assert "return mode_read_status;" in inic_check
mode_read_pos = inic_compact.index(mode_read_call)
mode_parse_pos = inic_compact.index(mode_parse_call)
mode_error_pos = inic_compact.index(mode_error_gate)
mode_gate_pos = inic_compact.index(mode_gate)
guest_state_pos = inic_compact.index("status = wireless_guest_interface_state_checked(")
guest_action_pos = inic_compact.index("status = control_guest_rt(1, 1)")
assert mode_read_pos < mode_parse_pos < mode_error_pos < mode_gate_pos < guest_state_pos < guest_action_pos
assert "saved_errno = errno;" in inic_compact[mode_read_pos:mode_parse_pos]
guest_state_check = "status = wireless_guest_interface_state_checked(IFNAME_INIC_GUEST,"
guest_state_error = "if (status != 0)"
guest_gate = "if (!guest_is_up)"
assert guest_state_check in " ".join(inic_check.split())
assert guest_state_error in inic_check
assert "iNIC guest AP state is unknown; recovery deferred until the next health check" in inic_check
assert guest_gate in inic_check
assert "is_guest_allowed_rt()" not in inic_check
assert "wireless_guest_allowed_checked(0, &guest_allowed)" in inic_check
assert "iNIC guest AP schedule is unknown; recovery deferred until the next health check" in inic_check
assert "is_interface_up(IFNAME_INIC_GUEST)" not in inic_check
guest_state_call_pos = inic_check.index("wireless_guest_interface_state_checked(")
guest_state_error_pos = inic_check.index(guest_state_error, guest_state_call_pos)
guest_state_return_pos = inic_check.index("return status;", guest_state_error_pos)
guest_state_gate_pos = inic_check.index(guest_gate)
schedule_check_pos = inic_check.index("wireless_guest_allowed_checked(0, &guest_allowed)")
schedule_error_pos = inic_check.index("if (status != 0)", schedule_check_pos)
schedule_return_pos = inic_check.index("return status;", schedule_error_pos)
guest_action_gate_pos = inic_check.index("if (guest_allowed)", schedule_check_pos)
assert guest_state_call_pos < guest_state_error_pos < guest_state_return_pos < guest_state_gate_pos
assert guest_state_gate_pos < schedule_check_pos < schedule_error_pos < schedule_return_pos < guest_action_gate_pos < inic_check.index("status = control_guest_rt(1, 1);")
assert "test_unknown_guest_link_state_still_requests_down" in read("trunk/user/rc/src/tests/wireless_guest_isolation_policy.c")
assert "wireless_guest_isolation_link_state(-1, EACCES, ENODEV," in read("trunk/user/rc/src/tests/wireless_guest_isolation_policy.c")
assert "status = control_guest_rt(1, 1);" in inic_check
assert "status < 0" in inic_check
assert "wireless_radio_status_success(status)" not in inic_check
assert "wif_control_success(IFNAME_INIC_GUEST, 1)" not in inic_check
assert inic_check.index(guest_gate) < inic_check.index("status = control_guest_rt(1, 1);")
guest_action = "status = control_guest_rt(1, 1);"
guest_action_pos = inic_check.index(guest_action)
guest_failure_pos = inic_check.index("if (status < 0)", guest_action_pos)
guest_failure_log_pos = inic_check.index("iNIC guest AP recovery deferred until the next health check", guest_failure_pos)
guest_failure_return_pos = inic_check.index(disable_return, guest_failure_pos)
assert guest_action_pos < guest_failure_pos < guest_failure_log_pos < guest_failure_return_pos
assert "iNIC guest AP recovery deferred until the next health check (status=%d)" in inic_check
assert "wireless_guest_schedule_policy.h" in wifi
schedule_reader = function_body(wifi, "wireless_guest_schedule_read_value(struct nvram_transaction *transaction,")
schedule_resolver = function_body(wifi, "wireless_guest_allowed_checked(int is_5g, int *allowed)")
assert "wireless_apcli_snapshot_text(transaction,name,buffer,buffer_size)" in "".join(schedule_reader.split())
assert "nvram_get_checked(" not in schedule_reader
radio_schedule_reader = function_body(
    wifi,
    "wireless_radio_schedule_read_value(struct nvram_transaction *transaction,")
assert "wireless_guest_schedule_read_value(" in radio_schedule_reader
assert "nvram_get_checked(" not in radio_schedule_reader
assert "wireless_guest_schedule_band_keys(" in schedule_resolver
for key in ("rt_guest_enable", "rt_guest_date_x", "rt_guest_time_x", "rt_guest_time2_x",
            "wl_guest_enable", "wl_guest_date_x", "wl_guest_time_x", "wl_guest_time2_x"):
    assert '"' + key + '"' in schedule_policy
schedule_resolver_compact = "".join(schedule_resolver.split())
assert "nvram_transaction_begin(&transaction)" in schedule_resolver_compact
assert "rc_wan_nvram_copy_value(wireless_apcli_snapshot_get,&transaction,enabled_key," in schedule_resolver_compact
assert "wireless_radio_nvram_flag_status(1,0,enabled_value,&enabled)" in schedule_resolver_compact
assert "wireless_guest_schedule_read_value(&transaction," in schedule_resolver_compact
assert "nvram_transaction_end(&transaction)" in schedule_resolver_compact
assert "wireless_radio_snapshot_finish_status(" in schedule_resolver_compact
assert "nvram_get_checked(" not in schedule_resolver
assert "wireless_guest_schedule_resolve" in schedule_resolver
assert "wireless_guest_schedule_time_allowed" in schedule_resolver
timecheck = function_body(wifi, "timecheck_wifi(int is_aband,")
assert "wireless_guest_schedule_time_allowed" in timecheck
assert "get_enabled_guest_rt" not in schedule_resolver
for token in ("wireless_guest_schedule_time_allowed", "wireless_guest_schedule_resolve",
              "wireless_guest_schedule_value_copy_status", "DOW_MASK_SUN", "DOW_MASK_SAT"):
    assert token in schedule_policy
copy_policy = function_body(
    schedule_policy, "wireless_guest_schedule_value_copy_status(")
assert "i < buffer_size" in copy_policy
assert "return EOVERFLOW;" in copy_policy
assert "test_schedule_value_copy_is_bounded" in schedule_test
assert "test_band_schedule_key_mapping" in schedule_test
length_check = function_body(schedule_policy, "wireless_guest_schedule_string_length_is(")
date_check = function_body(schedule_policy, "wireless_guest_schedule_date_valid(")
time_check = function_body(schedule_policy, "wireless_guest_schedule_time_valid(")
assert "value[expected_length] == '\\0'" in length_check
assert "date[i] != '0' && date[i] != '1'" in date_check
assert "time[i] < '0' || time[i] > '9'" in time_check
for bound in ("begin_hour <= 23", "begin_minute <= 59", "end_hour <= 23", "end_minute <= 59"):
    assert bound in time_check
for token in ("test_legacy_defaults", "test_weekday_and_weekend_windows",
              "test_weekday_overnight_window", "test_weekend_and_week_boundary_overnight",
              "test_cross_day_uses_previous_days_window",
              "test_malformed_values_keep_legacy_unrestricted_default", "test_checked_status_is_fail_closed"):
    assert token in schedule_test
schedule_logic = function_body(schedule_policy, "wireless_guest_schedule_time_allowed(")
schedule_compact = " ".join(schedule_logic.split())
assert "previous_dow = weekday == 0 ? DOW_MASK_SAT : (current_dow >> 1);" in schedule_compact
assert "previous_is_weekend = (weekday == 0 || weekday == 1);" in schedule_compact
assert "if ((scheduled_dow & previous_dow) &&" in schedule_compact
assert "previous_begin >= previous_end && current_min <= previous_end" in schedule_compact
assert inic_check.rstrip().endswith("return 0;")
assert "wireless_radio_restart_status(0, 256)" in read("trunk/user/rc/src/tests/wireless_radio_policy.c")

# RT3352 startup must keep the switch port isolated while RGMII/rai0
# initialize, then apply the requested state through the same checked radio
# transition used by runtime toggles. Radio-on must reapply RadioOn and TxPower
# before the switch port is exposed; radio-off must complete before rai0 up.
inic_start = function_body(wifi, "start_inic_mii(int inic_enabled, int radio_on, int requires_8021x, int *cleanup_failure_status_out)")
inic_start_compact = "".join(inic_start.split())
initial_isolate = "operation_status = phy_isolate_inic(1);"
rgmii_enable = "operation_status = phy_disable_inic(0);"
radio_off_transition = (
    "wireless_inic_radio_transition_report_cleanup(0,&wireless_inic_radio_ops,&radio_context,&radio_transition_cleanup_status)"
)
radio_on_transition = (
    "wireless_inic_radio_transition_report_cleanup(1,&wireless_inic_radio_ops,&radio_context,&radio_transition_cleanup_status)"
)
ifup_errno_clear = "errno=0;"
ifup_call = "operation_status=wif_control(ifname_inic,1);"
ifup_errno_capture = "operation_errno=errno;"
ifup_normalize = (
    "operation_status=wireless_radio_shutdown_operation_status(operation_status,operation_errno);"
)
ifup_failure_gate = "if(operation_status!=0){"
ifup_errno_restore = "errno=-operation_status;"
ifup_failure_jump = "gotofail_start;"
bridge_call = "wireless_bridge_membership_record("
assert "wireless_inic_radio_context_t radio_context;" in inic_start
assert "radio_context.ifname = ifname_inic;" in inic_start
assert "wireless_bridge_membership_record(&all_started,ifname_inic,requires_8021x);" in inic_start_compact
assert "nvram_wlan_get(" not in inic_start
assert initial_isolate in inic_start
assert rgmii_enable in inic_start
assert radio_off_transition in inic_start_compact
assert radio_on_transition in inic_start_compact
assert inic_start_compact.index(initial_isolate.replace(" ", "")) < inic_start_compact.index(rgmii_enable.replace(" ", ""))
ifup_normalize_at = inic_start_compact.index(ifup_normalize)
ifup_failure_gate_at = inic_start_compact.index(ifup_failure_gate, ifup_normalize_at)
ifup_errno_restore_at = inic_start_compact.index(ifup_errno_restore, ifup_failure_gate_at)
ifup_failure_jump_at = inic_start_compact.index(ifup_failure_jump, ifup_failure_gate_at)
assert (
    inic_start_compact.index(radio_off_transition)
    < inic_start_compact.index(ifup_errno_clear)
    < inic_start_compact.index(ifup_call)
    < inic_start_compact.index(ifup_errno_capture)
    < ifup_normalize_at
    < ifup_failure_gate_at
    < ifup_errno_restore_at
    < ifup_failure_jump_at
    < inic_start_compact.index(radio_on_transition)
    < inic_start_compact.index(bridge_call)
)
assert "wif_control_success(ifname_inic,1)" not in inic_start_compact
assert "radio-transition=%d" in inic_start
assert "phy_isolate_inic(0)" not in inic_start_compact
assert "wireless_inic_radio_disable_hardware(" not in inic_start_compact
assert 'doSystem("iwpriv %s set %s=%d", ifname_inic, "RadioOn", 0)' not in inic_start_compact

# A disabled iNIC must report incomplete port/VIF teardown through the
# cleanup-status output so init_bridge() cannot expose br0 on uncertainty.
disable_marker = "/* Force-disable path: confirm interface-down before bridge detach. */"
disable_pos = inic_start.index(disable_marker)
disable_path = inic_start[disable_pos:]
disable_steps = (
    "interface_cleanup_status = wireless_startup_disable_interfaces(",
    "isolation_cleanup_status = phy_isolate_inic(1);",
    "rgmii_cleanup_status = phy_disable_inic(1);",
    "cleanup_status = wireless_inic_start_cleanup_failure_status(",
    "*cleanup_failure_status_out = wireless_radio_status_merge(",
)
disable_positions = [disable_path.index(step) for step in disable_steps]
assert disable_positions == sorted(disable_positions)
assert "if (cleanup_status != 0)" in disable_path
assert "test_inic_force_disable_failure_is_reported_to_bridge" in read(
    "trunk/user/rc/src/tests/wireless_radio_policy.c"
)

radio_policy_test = read("trunk/user/rc/src/tests/wireless_radio_policy.c")
assert "test_inic_radio_enable_orders_power_before_unisolation_and_publication" in radio_policy_test
assert "test_inic_radio_disable_isolates_before_power_off_and_publication" in radio_policy_test
assert "test_txpower_nvram_read_status_fails_closed" in radio_policy_test

# The MTK ESW backend does not implement the iNIC isolation/RGMII controls.
# Its former N.A. stubs returned success, making the higher-level radio path
# believe that isolation and port control had succeeded when no ioctl ran.
assert '#include "inic_switch_backend_policy.h"' in mtk_switch
assert "EOPNOTSUPP" in mtk_inic_policy
assert "errno = EOPNOTSUPP;" in mtk_inic_policy
for signature in ("inline int phy_isolate_inic(", "inline int phy_disable_inic("):
    body = function_body(mtk_switch, signature)
    assert "return inic_switch_backend_unsupported();" in body
    assert "return 0;" not in body
assert "test_unsupported_capability_is_not_reported_as_success" in mtk_inic_test
assert "MTK iNIC unsupported-capability policy: PASS" in mtk_inic_test


paths = (
    ".github/workflows/inicd-signal-stability.yml",
    "scripts/check_inicd_signals.py",
    "trunk/user/rc/src/inicd.c",
    "trunk/user/rc/src/service_start_status.h",
    "trunk/user/rc/src/tests/service_start_status.c",
    "trunk/user/rc/src/inicd_lifecycle_lock.h",
    "trunk/user/rc/src/tests/inicd_lifecycle_lock.c",
    "trunk/user/rc/src/inicd_signal_policy.h",
    "trunk/user/rc/src/tests/inicd_signal_policy.c",
    "trunk/user/rc/src/net_wifi.c",
    "trunk/user/rc/src/switch_mtk_esw.c",
    "trunk/user/rc/src/inic_switch_backend_policy.h",
    "trunk/user/rc/src/tests/inic_switch_backend_policy.c",
    "trunk/user/rc/src/wireless_guest_schedule_policy.h",
    "trunk/user/rc/src/tests/wireless_guest_schedule_policy.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/Makefile",
    "trunk/user/rc/Makefile",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path

print("iNIC signal deferral and daemon lifecycle source contracts: PASS")
