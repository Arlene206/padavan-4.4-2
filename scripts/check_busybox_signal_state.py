#!/usr/bin/env python3
"""Guard BusyBox's shared async-signal-safe signal-number storage."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIBBB = (ROOT / "trunk/user/busybox/busybox-1.24.x/include/libbb.h").read_text()
SOURCE = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/signals.c").read_text()
POLICY = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/signal_state_policy.h").read_text()
TEST = (ROOT / "trunk/user/busybox/busybox-1.24.x/libbb/tests/signal_state_policy.c").read_text()


def require(ok, message):
    if not ok:
        raise SystemExit("BusyBox shared signal-state contract: FAIL: " + message)


require("extern volatile sig_atomic_t bb_got_signal;" in LIBBB,
        "public declaration must use volatile sig_atomic_t")
require("volatile sig_atomic_t bb_got_signal;" in SOURCE and
        "smallint bb_got_signal;" not in SOURCE,
        "definition must use the same signal-safe scalar type")
require('#include "signal_state_policy.h"' in SOURCE,
        "shared handler must use the unit-tested signal-state helper")
start = SOURCE.index("void record_signo(int signo)")
end = SOURCE.index("}", start)
body = SOURCE[start:end]
require("int saved_errno = errno;" in body and
        "bb_signal_state_record(&bb_got_signal, signo);" in body and
        "errno = saved_errno;" in body,
        "standard signal handler must store atomically and preserve errno")
require("volatile sig_atomic_t *pending" in POLICY and
        "*pending = (sig_atomic_t)signo;" in POLICY,
        "policy helper must only write a volatile sig_atomic_t object")
for name in ("test_record_signo_stores_atomic_signal_values",
             "test_null_signal_state_is_ignored"):
    require(name in TEST and name + "();" in TEST,
            "missing signal-state regression: " + name)

print("BusyBox shared signal-state contract: PASS")
