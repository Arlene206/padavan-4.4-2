#!/usr/bin/env python3
"""Source contract for PID 1 shutdown grace waits and retry-alarm fallback."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


init = (ROOT / "trunk/user/rc/src/init.c").read_text(encoding="utf-8")
policy = (ROOT / "trunk/user/rc/src/pid1_signal_policy.h").read_text(encoding="utf-8")
test = (ROOT / "trunk/user/rc/src/tests/pid1_signal_policy.c").read_text(encoding="utf-8")
sync_wait_policy = (ROOT / "trunk/user/rc/src/pid1_sync_child_wait_policy.h").read_text(encoding="utf-8")
sync_wait_test = (ROOT / "trunk/user/rc/src/tests/pid1_sync_child_wait_policy.c").read_text(encoding="utf-8")
workflow = (ROOT / ".github/workflows/pid1-emergency-shutdown-wait.yml").read_text(encoding="utf-8")

assert '#include "pid1_signal_policy.h"' in init
assert '#include "service_wait_policy.h"' in init
block = body(init, "pid1_emergency_shutdown_block_signals(void *context)")
assert "sigfillset(&all_signals)" in block
assert "pid1_signal_update_mask(sigprocmask, SIG_BLOCK" in block

terminate = body(init, "pid1_emergency_shutdown_terminate_children(void *context)")
assert "kill(-1, SIGTERM)" in terminate

wait = body(init, "pid1_emergency_shutdown_wait_grace(void *context)")
assert "service_wait_seconds(1)" in wait
assert "errno > 0 ? errno : EIO" in wait

sequence = body(policy, "pid1_signal_emergency_shutdown_grace_wait(")
assert sequence.index("block_signals(context)") < sequence.index("terminate_children(context)")
assert sequence.index("terminate_children(context)") < sequence.index("wait_grace(context)")
assert "pid1_signal_status_merge" in sequence

handler = body(init, "handle_sig_fatal(int sig)")
shutdown = handler.index("shutdown_router(0);")
grace = handler.index("pid1_signal_emergency_shutdown_grace_wait(", shutdown)
sync = handler.index("sync();", grace)
reboot = handler.index("reboot(RB_AUTOBOOT);", sync)
assert shutdown < grace < sync < reboot
assert "sleep(1)" not in handler[grace:sync]
assert "emergency shutdown grace interval incomplete" in handler

for marker in (
    "test_pid1_emergency_shutdown_blocks_then_terminates_then_waits",
    "fixture.order[0] == 1",
    "fixture.order[1] == 2",
    "fixture.order[2] == 3",
    "fixture.block_status = EACCES",
):
    assert marker in test, marker

for path in (
    "trunk/user/rc/src/init.c",
    "trunk/user/rc/src/pid1_signal_policy.h",
    "trunk/user/rc/src/tests/pid1_signal_policy.c",
    "scripts/check_pid1_emergency_shutdown_wait.py",
):
    assert workflow.count(path) >= 2, path
assert "service_wait_seconds(1)" in init
assert "test_pid1_emergency_shutdown_blocks_then_terminates_then_waits" in test

alarm_scheduler = body(policy, "pid1_signal_alarm_schedule_earliest_with_ops(")
assert "get_timer(ITIMER_REAL, &current_timer)" in alarm_scheduler
assert "pid1_signal_itimer_deadline_is_earlier(&current_timer, delay)" in alarm_scheduler
assert "set_timer(ITIMER_REAL, &requested_timer, NULL)" in alarm_scheduler
assert "saved_errno > 0 ? saved_errno : EIO" in alarm_scheduler
assert "test_pid1_alarm_schedule_uses_precise_deadlines" in test
assert "init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS);" in init
assert init.count("init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS);") == 2
assert "init_schedule_alarm_earliest(5U);" in init
assert "alarm(INIT_MDEV_RETRY_DELAY_SECONDS)" not in init
assert "alarm(5);" not in init

fallback_scheduler = body(init, "init_schedule_alarm_earliest(unsigned int seconds)")
assert "pid1_signal_alarm_schedule_earliest_with_fallback(" in fallback_scheduler
assert "&alarm_fallback_state" in fallback_scheduler
assert "bounded polling fallback" in fallback_scheduler
fallback_policy = body(policy, "pid1_signal_alarm_schedule_earliest_with_fallback_ops(")
assert "pid1_signal_alarm_schedule_earliest_with_ops(" in fallback_policy
assert "pid1_signal_alarm_fallback_record_failure(" in fallback_policy
assert "alarm_fallback_state.remaining.tv_sec != 0" in init
assert "nanosleep(&fallback_wait_request" in init
assert "pid1_signal_alarm_fallback_advance" in init
assert "pid1_signal_alarm_fallback_clear(&alarm_fallback_state)" in init
assert "sleep(1U)" in init  # Emergency recovery if nanosleep itself fails.
for marker in (
    "test_pid1_alarm_scheduler_failure_preserves_interrupted_remainder",
    "remaining.tv_nsec = 750000000L",
    "remaining.tv_nsec = 500000000L",
    "remaining.tv_nsec = 250000000L",
    "pid1_signal_alarm_fallback_update_remaining(&state, &remaining)",
    "pid1_signal_alarm_fallback_clear(NULL)",
    "test_pid1_alarm_scheduler_fallback_is_armed_for_notification_retries",
    "test_pid1_alarm_fallback_expiry_after_interruption",
):
    assert marker in test, marker

print("PID 1 alarm fallback polling preserves deadlines and remains signal-responsive: PASS")

fallback_wait = body(init, "init_main_loop(void)")
fallback_wait_start = fallback_wait.index(
    "if (alarm_fallback_state.remaining.tv_sec != 0"
)
fallback_wait_block = fallback_wait[fallback_wait_start:]
restore_mask_at = fallback_wait_block.index(
    "init_main_loop_restore_work_mask("
)
pending_check_at = fallback_wait_block.index(
    "if (!signal_state.usr1_pending &&"
)
slice_at = fallback_wait_block.index(
    "pid1_signal_alarm_fallback_wait_slice("
)
sleep_at = fallback_wait_block.index("nanosleep(&fallback_wait_request")
advance_at = fallback_wait_block.index(
    "pid1_signal_alarm_fallback_advance("
)
reblock_at = fallback_wait_block.index(
    "pid1_signal_alarm_fallback_wait_block_mask("
)
assert restore_mask_at < pending_check_at < slice_at < sleep_at < advance_at < reblock_at
assert "wait_mask_ready = 0;" in fallback_wait_block[restore_mask_at:pending_check_at]
assert "wait_mask_ready = 1;" in fallback_wait_block[reblock_at:]
assert "signal_state.shutdown_pending" in fallback_wait_block[pending_check_at:sleep_at]
restore_loop_helper = body(init, "init_main_loop_restore_work_mask(")
assert "pid1_signal_alarm_fallback_wait_restore_mask(" in restore_loop_helper
assert "*original_mask_ready = 0;" in restore_loop_helper
assert "*work_mask_recovery_pending = 1;" in restore_loop_helper
assert "pid1_sigchld_reap_polling = 1;" in restore_loop_helper
assert "queued-work signals were safely unblocked" in restore_loop_helper
assert fallback_wait_block.index("if (mask_status != 0)") > restore_mask_at
assert "work_mask_recovery_pending" in fallback_wait
assert "while (!work_mask_recovery_pending &&" in fallback_wait
assert "SIG_UNBLOCK, &wait_mask, NULL" in fallback_wait
assert "work_mask_recovery_pending = 0;" in fallback_wait
assert "fake_alarm_fallback_mask.fail_call_2 = 6" in test
assert "fallback_status == EBUSY" in test
assert "PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS" in policy
restore_policy = body(policy, "pid1_signal_alarm_fallback_wait_restore_mask(")
reblock_policy = body(policy, "pid1_signal_alarm_fallback_wait_block_mask(")
slice_policy = body(policy, "pid1_signal_alarm_fallback_wait_slice(")
advance_policy = body(policy, "pid1_signal_alarm_fallback_advance(")
assert "SIG_SETMASK" in restore_policy and "pid1_signal_update_mask" in restore_policy
assert "SIG_UNBLOCK" in restore_policy and "wait_mask" in restore_policy
assert "fallback_status_out" in restore_policy
assert "errno = restore_status" in restore_policy
assert "SIG_BLOCK" in reblock_policy and "pid1_signal_update_mask" in reblock_policy
assert "PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS" in slice_policy
assert "pid1_signal_timespec_subtract" in advance_policy
for marker in (
    "test_pid1_alarm_fallback_unblocks_and_reblocks_work_signals",
    "test_pid1_alarm_fallback_deadline_advances_in_bounded_slices",
    "SIGTERM", "SIGUSR1", "SIGALRM", "SIGCHLD",
):
    assert marker in test, marker

sync_wait = body(init, "run_shell(int timeout, int nowait,")
backoff = body(init, "init_sync_recovery_shell_wait_backoff(void)")
assert "service_wait_seconds(1U)" in backoff
assert "recovery shell wait backoff failed" in backoff
assert "errno = status" in backoff
backoff_report = body(init, "init_sync_recovery_shell_report_backoff_error(void *context, int error)")
assert "recovery shell polling backoff failed (status=%d)" in backoff_report
assert "switching to blocking wait" not in backoff_report
assert "test_positive_backoff_status_is_preserved_without_errno" in sync_wait_test
assert "pid1_sync_child_wait_with(" in sync_wait
assert "init_sync_recovery_shell_wait_ops" in sync_wait
assert "waitpid(pid, NULL, WNOHANG)" not in sync_wait
assert "(void)init_sync_recovery_shell_wait_backoff();" not in init

sync_policy_body = body(sync_wait_policy, "pid1_sync_child_wait_with(")
assert "blocking_wait ? 0 : WNOHANG" in sync_policy_body
assert "backoff_status != 0" in sync_policy_body
assert "backoff_error != EINTR" in sync_policy_body
assert "test_non_eintr_backoff_error_returns_to_pid1_without_blocking" in sync_wait_test
assert "blocking_wait = 1;" in sync_policy_body
assert "blocking_wait && waited_pid < 0 && wait_error == EINTR" in sync_policy_body
assert "record_reap_pending_fn(context)" in sync_policy_body
for adapter, expected in (
    ("init_sync_recovery_shell_waitpid(", "return waitpid(pid, status, options);"),
    ("init_sync_recovery_shell_backoff(", "return init_sync_recovery_shell_wait_backoff();"),
    ("init_sync_recovery_shell_shutdown_pending(", "return signal_state.shutdown_pending != 0;"),
    ("init_sync_recovery_shell_record_reaped(", "pid1_signal_record_child_reaped(&signal_state, (sig_atomic_t)pid);"),
    ("init_sync_recovery_shell_record_reap_pending(", "signal_state.reap_pending = 1;"),
):
    assert expected in body(init, adapter), adapter
for marker in (
    "test_interrupted_backoff_switches_to_blocking_wait_for_same_child",
    "test_interrupted_wnohang_switches_to_blocking_wait",
    "test_blocking_wait_retries_eintr_without_returning_to_wnohang_polling",
    "test_shutdown_during_backoff_schedules_reap_without_blocking",
    "test_shutdown_request_schedules_reap_and_returns",
    "test_blocking_wait_error_schedules_pid1_reap",
    "test_echild_is_recorded_as_already_reaped",
):
    assert marker in sync_wait_test, marker


shutdown_signals = init[
    init.index("static const int signals_shutdown[]"):
    init.index("};", init.index("static const int signals_shutdown[]")) + 2
]
assert "SIGPIPE" not in shutdown_signals
signal_setup = body(init, "init_signals(")
assert "pid1_signal_ignore_broken_pipe();" in signal_setup
reset_child_signals = init.split("static int\nreset_signals(void)\n{", 1)[1].split("\n}", 1)[0]
assert "pid1_signal_reset_broken_pipe();" in reset_child_signals
assert "pid1_signal_set_broken_pipe_action_with_ops(" in policy
assert "test_pid1_broken_pipe_disposition_is_scoped" in test

