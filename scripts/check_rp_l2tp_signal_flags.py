#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIBEVENT = ROOT / "trunk/user/rp-l2tp/rp-l2tp-0.5-rtn/libevent"
SOURCE = (LIBEVENT / "event_sig.c").read_text()
HEADER = (LIBEVENT / "event_signal_flag_policy.h").read_text()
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

print("rp-l2tp event loop uses sig_atomic_t signal flags: PASS")
