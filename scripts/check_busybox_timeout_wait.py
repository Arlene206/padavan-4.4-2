#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BUSYBOX / "miscutils/timeout.c").read_text()
HEADER = (BUSYBOX / "include/timeout_wait_policy.h").read_text()
TEST = (BUSYBOX / "miscutils/tests/timeout_wait_policy.c").read_text()

assert '#include "timeout_wait_policy.h"' in SOURCE
assert "timeout_wait_for_child(pid, &status, waitpid)" in SOURCE
assert "wait(&status)" not in SOURCE
assert "while (waited < 0 && errno == EINTR)" in HEADER
assert "if (waited != child)" in HEADER
assert 'bb_perror_msg("wait for timeout monitor %d"' in SOURCE
for marker in (
    "test_wait_retries_repeated_eintr_for_exact_monitor",
    "test_wait_preserves_terminal_error_after_eintr",
    "test_wait_rejects_zero_or_unexpected_child",
    "test_invalid_wait_arguments_are_rejected",
):
    assert marker in TEST

print("BusyBox timeout monitor exact-child wait integration: PASS")
