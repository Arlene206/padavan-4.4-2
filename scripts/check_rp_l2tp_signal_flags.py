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

assert '#include "event_signal_flag_policy.h"' in SOURCE
assert "rp_l2tp_signal_event_flag fired;" in SOURCE
assert "int fired;" not in SOURCE
assert "rp_l2tp_signal_event_record(&SignalHandlers[sig].fired);" in SOURCE
assert "rp_l2tp_signal_event_take(&SignalHandlers[i].fired)" in SOURCE
assert "typedef volatile sig_atomic_t rp_l2tp_signal_event_flag;" in HEADER
assert "sig_atomic_t pending = *flag;" in HEADER
assert "*flag = 0;" in HEADER
assert "event_signal_flag_policy.h" in MAKEFILE
assert "event_sig.o: event_sig.c $(HDRS)" in MAKEFILE
for marker in (
    "test_signal_event_flag_records_and_consumes_pending_event",
    "test_independent_signal_events_do_not_clear_each_other",
    "test_multiple_occurrences_coalesce_until_consumed",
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

print("rp-l2tp event loop uses async-signal-safe flag and errno handling: PASS")
