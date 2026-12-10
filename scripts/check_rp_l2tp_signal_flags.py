#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIBEVENT = ROOT / "trunk/user/rp-l2tp/rp-l2tp-0.5-rtn/libevent"
SOURCE = (LIBEVENT / "event_sig.c").read_text()
HEADER = (LIBEVENT / "event_signal_flag_policy.h").read_text()
PIPE_HEADER = (LIBEVENT / "rp_l2tp_signal_pipe_policy.h").read_text()
PIPE_TEST = (LIBEVENT / "tests/rp_l2tp_signal_pipe_policy.c").read_text()
MAKEFILE = (LIBEVENT / "Makefile.in").read_text()
TEST = (LIBEVENT / "tests/event_signal_flag_policy.c").read_text()
EVENT_SOURCE = (LIBEVENT / "event.c").read_text()
SELECT_HEADER = (LIBEVENT / "rp_l2tp_select_retry_policy.h").read_text()
SELECT_TEST = (LIBEVENT / "tests/select_retry_policy.c").read_text()

assert '#include "event_signal_flag_policy.h"' in SOURCE
assert "rp_l2tp_signal_event_flag fired;" in SOURCE
assert "int fired;" not in SOURCE
assert "rp_l2tp_signal_event_record(&SignalHandlers[sig].fired);" in SOURCE
assert "rp_l2tp_signal_event_take(&SignalHandlers[i].fired, i," in SOURCE
assert "typedef volatile sig_atomic_t rp_l2tp_signal_event_flag;" in HEADER
assert "rp_l2tp_signal_number_valid" in HEADER
assert "sigprocmask(how, set, old_set);" in HEADER
assert "mask_fn(SIG_BLOCK, &signal_set, &previous_mask, context)" in HEADER
assert "pending = *flag;" in HEADER
assert "*flag = 0;" in HEADER
assert "mask_fn(SIG_SETMASK, &previous_mask, NULL, context)" in HEADER
assert "if (pending)" in HEADER
assert "event_signal_flag_policy.h" in MAKEFILE
assert "event_sig.o: event_sig.c $(HDRS)" in MAKEFILE

do_pipe_start = SOURCE.index("DoPipe(EventSelector *es")
do_pipe_end = SOURCE.index("* %FUNCTION: sig_handler", do_pipe_start)
do_pipe = SOURCE[do_pipe_start:do_pipe_end]
assert "read(fd, buf, sizeof(buf));" in do_pipe
assert "PipeFull = 0;" in do_pipe
assert "rp_l2tp_signal_event_take(&SignalHandlers[i].fired, i," in do_pipe
assert do_pipe.index("read(fd, buf, sizeof(buf));") < do_pipe.index("PipeFull = 0;")
assert do_pipe.index("PipeFull = 0;") < do_pipe.index(
    "rp_l2tp_signal_event_take(&SignalHandlers[i].fired, i,"
)
assert "SignalHandlers[i].handler(i);" in do_pipe
assert "rp_l2tp_signal_pipe_wakeup(Pipe[1], &PipeFull, i, write);" in do_pipe

signal_handler = SOURCE.split("sig_handler(int sig)", 1)[1].split(
    "/*", 1
)[0]
assert "rp_l2tp_signal_number_valid(sig, MAX_SIGNALS)" in signal_handler
event_register = SOURCE.split("Event_HandleSignal(EventSelector *es", 1)[1].split(
    "/*", 1
)[0]
assert "rp_l2tp_signal_number_valid(sig, MAX_SIGNALS)" in event_register
assert event_register.index("rp_l2tp_signal_number_valid") < event_register.index("SetupPipes(es)")

for marker in (
    "test_signal_arriving_during_restore_is_not_lost",
    "test_new_signal_after_empty_snapshot_remains_pending",
    "test_block_failure_preserves_pending_flag_and_output",
    "test_restore_failure_requeues_captured_and_new_events",
    "test_valid_signal_index_is_strictly_bounded",
    "test_invalid_take_arguments_are_rejected",
):
    assert marker in TEST

assert '#include "rp_l2tp_signal_pipe_policy.h"' in SOURCE
assert "rp_l2tp_signal_pipe_wakeup(Pipe[1], &PipeFull, sig, write);" in SOURCE
assert "int saved_errno = errno;" in PIPE_HEADER
assert "errno = saved_errno;" in PIPE_HEADER
assert "write_errno == EAGAIN" in PIPE_HEADER
assert "written == 1" in PIPE_HEADER
assert "test_failed_signal_pipe_write_preserves_errno" in PIPE_TEST
assert "test_interrupted_write_keeps_pipe_flag_clear_for_retry" in PIPE_TEST
assert "test_successful_write_marks_pipe_readable" in PIPE_TEST
assert "test_full_pipe_does_not_write_or_change_errno" in PIPE_TEST

assert '#include "rp_l2tp_select_retry_policy.h"' in EVENT_SOURCE
assert "readfds_template = readfds;" in EVENT_SOURCE
assert "writefds_template = writefds;" in EVENT_SOURCE
assert "rp_l2tp_select_retry(maxfd + 1," in EVENT_SOURCE
assert "foundTimeoutEvent ? &abs_timeout : NULL" in EVENT_SOURCE
assert "if (result < 0 && errno == EINTR)" in SELECT_HEADER
assert "read_snapshot = *read_template;" in SELECT_HEADER
assert "write_snapshot = *write_template;" in SELECT_HEADER
assert "*read_result = read_snapshot;" in SELECT_HEADER
assert "*write_result = write_snapshot;" in SELECT_HEADER
assert "rp_l2tp_remaining_timeout(&timeout, deadline, &now)" in SELECT_HEADER
for marker in (
    "test_eintr_rebuilds_sets_and_recomputes_deadline",
    "test_eintr_without_timer_still_restores_fdsets",
    "test_aliased_templates_are_restored_after_eintr",
    "test_non_eintr_error_is_returned_without_retry",
    "test_expired_deadline_is_clamped_to_zero",
    "test_invalid_arguments_are_rejected",
):
    assert marker in SELECT_TEST
assert "rp_l2tp_select_retry_policy.h" in MAKEFILE

print("rp-l2tp event loop uses async-signal-safe flag and errno handling: PASS")
