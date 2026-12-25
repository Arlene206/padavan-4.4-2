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
assert "pid1_signal_alarm_fallback_update_remaining" in init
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

print("PID 1 alarm deadlines preserve exact nanosleep remainder across EINTR: PASS")

fallback_wait = body(init, "init_main_loop(void)")
fallback_wait_start = fallback_wait.index(
    "if (alarm_fallback_state.remaining.tv_sec != 0"
)
fallback_wait_block = fallback_wait[fallback_wait_start:]
restore_mask_at = fallback_wait_block.index(
    "pid1_signal_alarm_fallback_wait_restore_mask("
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
assert "PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS" in policy
restore_policy = body(policy, "pid1_signal_alarm_fallback_wait_restore_mask(")
reblock_policy = body(policy, "pid1_signal_alarm_fallback_wait_block_mask(")
slice_policy = body(policy, "pid1_signal_alarm_fallback_wait_slice(")
advance_policy = body(policy, "pid1_signal_alarm_fallback_advance(")
assert "SIG_SETMASK" in restore_policy and "pid1_signal_update_mask" in restore_policy
assert "SIG_BLOCK" in reblock_policy and "pid1_signal_update_mask" in reblock_policy
assert "PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS" in slice_policy
assert "pid1_signal_timespec_subtract" in advance_policy
for marker in (
    "test_pid1_alarm_fallback_unblocks_and_reblocks_work_signals",
    "test_pid1_alarm_fallback_deadline_advances_in_bounded_slices",
    "SIGTERM", "SIGUSR1", "SIGALRM", "SIGCHLD",
):
    assert marker in test, marker

sync_wait = body(init, "run_shell(int timeout, int nowait)")
backoff = body(init, "init_sync_recovery_shell_wait_backoff(void)")
assert "service_wait_seconds(1U)" in backoff
assert "recovery shell wait backoff was repeatedly interrupted" in backoff
assert "errno = status" in backoff
assert sync_wait.count("init_sync_recovery_shell_wait_backoff()") == 3
assert "sleep(1)" not in sync_wait

interrupted = sync_wait.index("if (waited_pid < 0 && errno == EINTR)")
shutdown_check = sync_wait.index("if (signal_state.shutdown_pending)", interrupted)
interrupted_backoff = sync_wait.index(
    "(void)init_sync_recovery_shell_wait_backoff();", interrupted
)
interrupted_continue = sync_wait.index("continue;", interrupted_backoff)
assert interrupted < shutdown_check < interrupted_backoff < interrupted_continue
assert "return -1" not in sync_wait[interrupted_backoff:interrupted_continue]
assert sync_wait.count("(void)init_sync_recovery_shell_wait_backoff();") == 3

for marker in (
    "test_pid1_synchronous_child_wait_backoff_is_bounded",
    "SERVICE_WAIT_MAX_INTERRUPTS + 1U",
    "fake_pid1_sync_wait_interrupted_sleep",
):
    assert marker in test, marker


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

