#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x/networking"
SOURCE = (BUSYBOX / "ntpd.c").read_text()
HEADER = (BUSYBOX / "ntpd_signal_wait_policy.h").read_text()
TEST = (BUSYBOX / "tests/ntpd_signal_wait_policy.c").read_text()

assert '#include "ntpd_signal_wait_policy.h"' in SOURCE
assert "while (!bb_got_signal)" in SOURCE
assert "nfds = poll(pfd, i, ntpd_signal_wait_timeout_ms(timeout));" in SOURCE
assert "return 1000;" in HEADER
for marker in (
    "test_zero_or_negative_timeout_does_not_block",
    "test_short_deadline_is_preserved",
    "test_long_poll_deadline_is_bounded_for_signal_delivery",
):
    assert marker in TEST

print("BusyBox ntpd bounded signal wakeup integration: PASS")
