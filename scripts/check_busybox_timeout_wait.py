#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BUSYBOX / "miscutils/timeout.c").read_text()
HEADER = (BUSYBOX / "include/timeout_wait_policy.h").read_text()
TEST = (BUSYBOX / "miscutils/tests/timeout_wait_policy.c").read_text()

assert '#include "timeout_wait_policy.h"' in SOURCE
assert "timeout_wait_for_child(pid, &status, waitpid)" in SOURCE
countdown = SOURCE[SOURCE.index("grandchild:") : SOURCE.index("/* The parent may exit")]
assert "timeout_sleep_full_interval(1U, sleep)" in countdown
assert countdown.index("timeout_sleep_full_interval(1U, sleep)") < countdown.index("if (--timeout <= 0)")
assert "sleep(1);" not in countdown
assert "while (seconds != 0)" in HEADER
assert "seconds = sleep_fn(seconds);" in HEADER
assert "wait(&status)" not in SOURCE
assert "while (waited < 0 && errno == EINTR)" in HEADER
assert "if (waited != child)" in HEADER
assert 'bb_perror_msg("wait for timeout monitor %d"' in SOURCE
for marker in (
    "test_sleep_completes_full_interval_from_unslept_remainder",
    "test_sleep_rejects_missing_callback",
    "test_wait_retries_repeated_eintr_for_exact_monitor",
    "test_wait_preserves_terminal_error_after_eintr",
    "test_wait_rejects_zero_or_unexpected_child",
    "test_invalid_wait_arguments_are_rejected",
):
    assert marker in TEST

print("BusyBox timeout monitor interrupted-sleep countdown and exact-child wait integration: PASS")
