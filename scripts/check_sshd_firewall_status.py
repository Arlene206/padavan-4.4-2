#!/usr/bin/env python3
"""Check fail-closed SSH listener handling after public firewall refresh errors."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
SERVICES = (RC / "services.c").read_text()
POLICY = (RC / "sshd_daemon_policy.h").read_text()
TEST = (RC / "tests/sshd_daemon_policy.c").read_text()


def body(source: str, signature: str) -> str:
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


def compact(source: str) -> str:
    return re.sub(r"\s+", "", source)


MATCH_POLICY = (RC / "firewall_nvram_match_policy.h").read_text()

assert "sshd_firewall_failure_requires_stop" in POLICY
policy_body = body(POLICY, "sshd_firewall_failure_requires_stop(")
assert "firewall_status!=0" in compact(policy_body)
assert "after_state!=PROCESS_PRESENCE_ABSENT" in compact(policy_body)

restart = body(SERVICES, "restart_sshd_unlocked(void)")
match_reader = body(SERVICES, "service_nvram_match_status(")
assert "nvram_get_checked(param_name, &text)" in match_reader
assert "firewall_nvram_match_status(api_result, saved_errno, text" in match_reader
assert "sshd_firewall_refresh_required(before_state, after_state)" in restart
assert "sshd_firewall_refresh_required(before_state, after_state)" in restart
assert "firewall_refresh_needed = firewall_refresh_needed ||" in restart
assert "sshd_restart_final_state_requires_stop(" in restart
restart_compact = compact(restart)
assert "final_stop_status" not in restart
assert "final_scan_error" not in restart
assert 'start_status=sshd_start_failure_recover(start_status,"finalpostcondition",&after_state,&scan_error);' in restart_compact
assert "firewall_refresh_needed=1;" in restart_compact[restart_compact.index('start_status=sshd_start_failure_recover(start_status,"finalpostcondition"'): ]
assert 'service_nvram_match_status(\n\t\t\t"sshd_wopen", "1", 0, &sshd_public_access)' in restart
assert 'service_nvram_match_status(\n\t\t\t\t"fw_enable_x", "1", 0, &firewall_enabled)' in restart
assert "if (firewall_config_status == 0 && sshd_public_access)" in restart
assert "firewall_status = firewall_config_status;" in restart
assert "firewall_errno = firewall_config_status;" in restart
assert "nvram_match(\"sshd_wopen\", \"1\")" not in restart
assert "nvram_match(\"fw_enable_x\", \"1\")" not in restart
assert "firewall_nvram_match_status" in MATCH_POLICY
assert "errno = 0;" in restart
assert "firewall_status = restart_firewall();" in restart
assert "firewall_errno = errno > 0 ? errno :" in restart
assert "sshd_firewall_failure_requires_stop(firewall_status, after_state)" in restart
assert "firewall_stop_status" not in restart
assert "firewall_stop_state" not in restart
assert "firewall_stop_scan_error" not in restart
assert 'firewall_status=sshd_start_failure_recover(firewall_status,"firewallrefresh",&after_state,&scan_error);' in restart_compact
assert "SSH listener confirmed stopped after firewall refresh failure" not in restart
assert "SSH listener may remain active after firewall refresh failure" not in restart
assert "if (firewall_status != 0)\n\t\terrno = firewall_errno > 0 ? firewall_errno : EIO;" in restart
assert "start_errno = errno > 0 ? errno : EIO;" in restart
assert "errno = start_errno > 0 ? start_errno : EIO;" in restart
assert restart.rindex("if (start_status != 0)") < restart.rindex("if (after_state == PROCESS_PRESENCE_UNKNOWN)") < restart.rindex("if (firewall_status != 0)\n\t\terrno = firewall_errno > 0")
assert restart.index("if (start_status == 0 && !final_postcondition_satisfied)") < restart.index("if (after_state == PROCESS_PRESENCE_UNKNOWN)")
assert restart.index("sshd_restart_final_state_requires_stop(") < restart.index("firewall_status = restart_firewall();")

final_postcondition_recovery = restart_compact.index('start_status=sshd_start_failure_recover(start_status,"finalpostcondition"')
final_postcondition_reconcile = restart_compact.index("firewall_refresh_needed=1;", final_postcondition_recovery)
firewall_call = restart_compact.index("firewall_status=restart_firewall();")
firewall_gate = restart_compact.index("sshd_firewall_failure_requires_stop(firewall_status,after_state)")
firewall_recovery = restart_compact.index('firewall_status=sshd_start_failure_recover(firewall_status,"firewallrefresh",&after_state,&scan_error);')
start_status_return = restart_compact.rindex("if(start_status!=0)")
unknown_state_return = restart_compact.rindex("if(after_state==PROCESS_PRESENCE_UNKNOWN)")
firewall_errno_restore = restart_compact.index("errno=firewall_errno>0?firewall_errno:EIO;", firewall_recovery)
firewall_return = restart_compact.rindex("returnfirewall_status;")
assert final_postcondition_recovery < final_postcondition_reconcile < firewall_call < firewall_gate < firewall_recovery < start_status_return < unknown_state_return < firewall_errno_restore < firewall_return

assert "test_sshd_firewall_config_read_preserves_match_and_backend_errors();" in TEST
assert "firewall_nvram_match_status" in TEST
assert "test_firewall_failure_requires_listener_shutdown();" in TEST
test = body(TEST, "test_firewall_failure_requires_listener_shutdown(void)")
assert test.count("sshd_firewall_failure_requires_stop(") == 6
for state in ("PROCESS_PRESENCE_ABSENT","PROCESS_PRESENCE_RUNNING",
              "PROCESS_PRESENCE_UNKNOWN","(enum process_presence)9"):
    assert state in test

print("SSH public-firewall failure listener shutdown contract: PASS")

# SSH/Dropbear detach from their launcher: verify the child, not eval(), before
# reporting success. Also gate the broad stop wrapper on a known initial state.
start_wrapper = body(SERVICES, "start_sshd_unlocked(void)")
start = body(SERVICES, "start_sshd_with_mode(int sshd_mode, int binary_preflight_done)")
mode_reader = body(SERVICES, "sshd_enabled_mode_read(int *sshd_mode)")
mode_policy = body(POLICY, "sshd_nvram_mode_status(")
start_policy = body(POLICY, "sshd_start_postcondition(")
restart_preflight_policy = body(POLICY, "sshd_restart_before_state_allows_stop(")
restart_stop_policy = body(POLICY, "sshd_restart_requires_stop(")
restart = body(SERVICES, "restart_sshd_unlocked(void)")

assert 'nvram_get_checked("sshd_enable", &value)' in mode_reader
assert "sshd_nvram_mode_status(api_result, saved_errno" in mode_reader
assert "return saved_errno > 0 ? saved_errno : EIO;" in mode_policy
assert "if (api_result != 1 || !value)" in mode_policy
assert "strtol(cursor, &end, 10)" in mode_policy
assert "if (parsed < 0 || parsed > 2)" in mode_policy
assert "api_result == 0" in mode_policy
assert "if (api_result < 0)" in mode_policy
assert "sshd_enabled_mode_read(&sshd_mode)" in start_wrapper
assert "start_sshd_with_mode(sshd_mode, 0)" in start_wrapper
assert 'nvram_get_int("sshd_enable")' not in start_wrapper
assert 'nvram_get_int("sshd_enable")' not in start
assert "test_checked_sshd_enable_mode_read();" in TEST
assert "test_sshd_enable_mode_rejects_unsupported_values();" in TEST
mode_range_test = body(TEST, "test_sshd_enable_mode_rejects_unsupported_values(void)")
for invalid_mode in ('"-1"', '"3"', '"-2147483648"', '"2147483647"'):
    assert invalid_mode in mode_range_test
assert mode_range_test.count("assert(mode == 77);") == 4

assert "process_presence_start_postcondition" in start_policy
recovery = body(SERVICES, "sshd_start_failure_recover(int failure_status, const char *phase,")
rollback_stop = body(SERVICES, "sshd_start_rollback_stop(void *context)")
rollback_scan = body(SERVICES, "sshd_start_rollback_scan(void *context, int *scan_error)")
rollback_wait = body(SERVICES, "sshd_start_rollback_wait(void *context, unsigned int seconds)")
assert "detached_daemon_start_rollback_with_grace_ops(" in recovery
assert "sshd_start_rollback_stop" in recovery
assert "sshd_start_rollback_scan" in recovery
assert "sshd_start_rollback_wait" in recovery
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in recovery and "3U" in recovery
assert "*final_state_out = after_stop;" in recovery
assert "*final_scan_error_out = scan_error;" in recovery
assert "sshd_failed_start_preserve_running_state(after_stop)" in recovery
assert "return stop_sshd_unlocked();" in rollback_stop
assert "return sshd_process_presence(scan_error);" in rollback_scan
assert "return service_wait_seconds(seconds);" in rollback_wait
assert recovery.index("detached_daemon_start_rollback_with_grace_ops(") < recovery.index("*final_state_out = after_stop;") < recovery.index("*final_scan_error_out = scan_error;") < recovery.index("sshd_failed_start_preserve_running_state(after_stop)") < recovery.index("errno = failure_errno;") < recovery.index("return rollback_status;")
assert "test_failed_start_rollback_reports_unconfirmed_absence();" in TEST
rollback_policy = body(POLICY, "sshd_failed_start_preserve_running_state(")
rollback_test = body(TEST, "test_failed_start_rollback_reports_unconfirmed_absence(void)")
assert "after_stop != PROCESS_PRESENCE_ABSENT" in rollback_policy
for state in ("PROCESS_PRESENCE_ABSENT", "PROCESS_PRESENCE_RUNNING",
              "PROCESS_PRESENCE_UNKNOWN", "(enum process_presence)9"):
    assert state in rollback_test
assert "PROCESS_PRESENCE_ABSENT" in restart_preflight_policy
assert "PROCESS_PRESENCE_RUNNING" in restart_preflight_policy
assert "process_state == PROCESS_PRESENCE_RUNNING" in restart_stop_policy
assert "test_restart_initial_inventory_gates_name_based_stop();" in TEST
assert "test_detached_start_requires_running_child();" in TEST

assert "if (sshd_mode != 1 && sshd_mode != 2)" in start
assert 'start_status = services_protected_listener_start_status("SSH");' in start
assert "if (start_status != 0)" in start
assert "return start_status;" in start
assert "sshd_process_name_for_mode(sshd_mode)" in start
assert "if (!process_name)" in start
assert "state = sshd_process_states_read(&scan_error," in start
assert "if (state == PROCESS_PRESENCE_UNKNOWN)" in start
assert "sshd_start_already_satisfied(sshd_mode, dropbear_state," in start
assert "if (state == PROCESS_PRESENCE_RUNNING)" in start
assert "stop_sshd_unlocked()" in start
assert "state = sshd_process_presence(&scan_error);" in start
assert 'logmessage(LOGNAME, "cannot verify SSH startup (errno=%d)",' in start
assert "start_errno);" in start[start.index("cannot verify SSH startup"): ]
assert 'start_status = eval("/usr/bin/sshd.sh", "start", "-s");' in start
assert 'start_status = eval("/usr/bin/sshd.sh", "start");' in start
assert "if (start_status != 0)" in start
assert "start_errno = rc_service_eval_failure_errno(start_status, errno);" in start
assert "errno = start_errno;" in start
assert 'logmessage(LOGNAME, "SSH launcher failed (status=%d, errno=%d)",' in start
assert "start_status, start_errno);" in start
assert 'sshd_start_failure_recover(start_errno, "launcher", NULL, NULL)' in start
assert 'sshd_start_failure_recover(start_status, "initial startup", NULL, NULL)' in start
assert 'sshd_start_failure_recover(-1, "process inventory", NULL, NULL)' in start
assert 'sshd_start_failure_recover(start_status, "retry", NULL, NULL)' in start
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in start
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in start
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in start
assert "sshd_process_presence(&scan_error)" in start
assert "if (sshd_mode == 1)" in start
assert "target_state = dropbear_state;" in start
assert "target_state = openssh_state;" in start
assert "other_state == PROCESS_PRESENCE_ABSENT" in start
assert "sshd_start_postcondition(start_status, target_state) == 0" in start
assert "rc_service_lifecycle_restore_errno(ETIMEDOUT);" in start
assert 'return sshd_start_failure_recover(-1, "readiness timeout", NULL, NULL);' in start
timeout_recover = start.index('return sshd_start_failure_recover(-1, "readiness timeout", NULL, NULL);')
assert start.index("rc_service_lifecycle_restore_errno(ETIMEDOUT);") < timeout_recover
launcher_start = start.index('start_status = eval("/usr/bin/sshd.sh", "start"')
launcher_failure = start.index("if (start_status != 0)", launcher_start)
launcher_errno_capture = start.index(
    "start_errno = rc_service_eval_failure_errno(start_status, errno);",
    launcher_failure,
)
launcher_errno_restore_before_log = start.index("errno = start_errno;", launcher_errno_capture)
launcher_log = start.index(
    '"SSH launcher failed (status=%d, errno=%d)"',
    launcher_errno_restore_before_log,
)
launcher_errno_restore_after_log = start.index("errno = start_errno;", launcher_log)
launcher_recovery = start.index(
    'return sshd_start_failure_recover(start_errno, "launcher", NULL, NULL);',
    launcher_errno_restore_after_log,
)
assert (
    launcher_start < launcher_failure < launcher_errno_capture
    < launcher_errno_restore_before_log < launcher_log
    < launcher_errno_restore_after_log < launcher_recovery
)
start_order = (
    start.index("if (sshd_mode != 1 && sshd_mode != 2)"),
    start.index('start_status = services_protected_listener_start_status("SSH");'),
    start.index("sshd_process_name_for_mode(sshd_mode)"),
    start.index("state = sshd_process_states_read(&scan_error,"),
    start.index("if (state == PROCESS_PRESENCE_UNKNOWN)"),
    start.index("sshd_start_already_satisfied(sshd_mode,"),
    start.index("if (state == PROCESS_PRESENCE_RUNNING)"),
    start.index("stop_sshd_unlocked()"),
    start.index("state = sshd_process_presence(&scan_error);"),
    launcher_start,
    start.index("if (start_status != 0)", launcher_start),
    start.index('service_start_probe_wait("SSH", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);'),
    start.index("for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++)"),
    start.index("state = sshd_process_states_read(&scan_error,", start.index("for (attempt")),
    start.index("if (sshd_mode == 1)", start.index("for (attempt")),
    start.index("sshd_start_postcondition(start_status, target_state) == 0"),
)
assert start_order == tuple(sorted(start_order))

assert "sshd_enabled_mode_read(&sshd_mode)" in restart
assert restart.index("sshd_enabled_mode_read(&sshd_mode)") < restart.index("before_state = sshd_process_presence(&scan_error);")
assert restart.index("sshd_enabled_mode_read(&sshd_mode)") < restart.index("stop_status = stop_sshd_unlocked();")
assert "start_sshd_with_mode(sshd_mode, 1)" in restart
assert 'nvram_get_int("sshd_enable")' not in restart
assert "before_state = sshd_process_presence(&scan_error);" in restart
assert "if (!sshd_restart_before_state_allows_stop(before_state))" in restart
assert "if (sshd_restart_requires_stop(before_state))" in restart
assert "stop_status = 0;" in restart
assert "stop_status = stop_sshd_unlocked();" in restart
assert "stopped_state = sshd_process_presence(&scan_error);" in restart
assert "sshd_start_after_stop_allowed(stop_status, stopped_state)" in restart
restart_order = (
    restart.index("before_state = sshd_process_presence(&scan_error);"),
    restart.index("if (!sshd_restart_before_state_allows_stop(before_state))"),
    restart.index("if (sshd_restart_requires_stop(before_state))"),
    restart.index("stop_status = stop_sshd_unlocked();"),
    restart.index("stopped_state = sshd_process_presence(&scan_error);"),
)
assert restart_order == tuple(sorted(restart_order))


# Both installed SSH backends participate in presence and stop decisions;
# selector-based startup must leave exactly the configured one running.
mode_name_policy = body(POLICY, "sshd_process_name_for_mode(")
assert 'if (sshd_mode == 1)' in mode_name_policy
assert 'return "dropbear";' in mode_name_policy
assert 'if (sshd_mode == 2)' in mode_name_policy
assert 'return "sshd";' in mode_name_policy
assert "return NULL;" in mode_name_policy
merge_policy = body(POLICY, "sshd_process_presence_merge(")
assert "dropbear_state == PROCESS_PRESENCE_UNKNOWN" in merge_policy
assert "openssh_state == PROCESS_PRESENCE_UNKNOWN" in merge_policy
assert "PROCESS_PRESENCE_RUNNING" in merge_policy
already_policy = body(POLICY, "sshd_start_already_satisfied(")
assert "dropbear_state == PROCESS_PRESENCE_RUNNING" in already_policy
assert "openssh_state == PROCESS_PRESENCE_RUNNING" in already_policy
presence = body(SERVICES, "sshd_process_presence(int *scan_error)")
presence_for_name = body(SERVICES, "sshd_process_presence_for_name(const char *process_name, int *scan_error)")
states = body(SERVICES, "sshd_process_states_read(int *scan_error,")
stop = body(SERVICES, "stop_sshd_unlocked(void)")
assert "sshd_process_states_read" in presence
assert "process_inventory_scan(process_name, &snapshot)" in presence_for_name
assert '"dropbear"' in states and '"sshd"' in states
assert "sshd_process_presence_merge" in states
assert 'service_names[0] = "dropbear";' in stop
assert 'service_names[1] = "sshd";' in stop
assert "service_names[2] = NULL;" in stop
assert "kill_services(service_names, 3, 1)" in stop
assert 'eval("/usr/bin/sshd.sh", "stop")' not in stop
assert "killall" not in stop
assert "test_process_name_selection_follows_enabled_mode();" in TEST
assert "test_process_inventory_merges_both_backends_fail_closed();" in TEST
assert "test_start_is_idempotent_only_for_selected_backend();" in TEST

# The public entry points own the inter-process lock; the implementation
# bodies above deliberately stay unlocked for nested recovery operations.
for public, internal in (
    ("start_sshd(void)", "start_sshd_unlocked()"),
    ("restart_sshd(void)", "restart_sshd_unlocked()"),
):
    entry = body(SERVICES, public)
    assert "sshd_lifecycle_lock_acquire()" in entry
    assert internal in entry
    assert "sshd_lifecycle_lock_finish(" in entry

stop_entry = body(SERVICES, "stop_sshd(void)")
stop_entry_compact = " ".join(stop_entry.split())
stop_finish = body(
    SERVICES,
    "sshd_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)",
)
assert "sshd_lifecycle_lock_acquire()" in stop_entry
assert "errno = 0;" in stop_entry
assert "status = stop_sshd_unlocked();" in stop_entry
assert "stop_errno = errno;" in stop_entry
assert "sshd_stop_lifecycle_lock_finish(lock_fd, status, stop_errno)" in stop_entry_compact
stop_call_at = stop_entry.index("status = stop_sshd_unlocked();")
stop_capture_at = stop_entry.index("stop_errno = errno;", stop_call_at)
stop_finish_at = stop_entry.index("sshd_stop_lifecycle_lock_finish(", stop_capture_at)
assert stop_entry.index("errno = 0;") < stop_call_at < stop_capture_at < stop_finish_at
assert "rc_service_stop_failure_errno(status, operation_errno)" in stop_finish
assert "sshd_lifecycle_lock_release(lock_fd)" in stop_finish
assert "if (status == 0)" in stop_finish

print("SSH detached-child startup, tri-state restart preflight and firewall rollback: PASS")

