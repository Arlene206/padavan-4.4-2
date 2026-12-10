#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIBEVENT = ROOT / "trunk/user/rp-l2tp/rp-l2tp-0.5-rtn/libevent"
SOURCE = (LIBEVENT / "event_sig.c").read_text()
HEADER = (LIBEVENT / "rp_l2tp_waitpid_policy.h").read_text()
MAKEFILE = (LIBEVENT / "Makefile.in").read_text()
TEST = (LIBEVENT / "tests/rp_l2tp_waitpid_policy.c").read_text()

child_handler = SOURCE.split("child_handler(int sig)", 1)[1].split(
    "/**********************************************************************", 1
)[0]
assert '#include "rp_l2tp_waitpid_policy.h"' in SOURCE
assert "rp_l2tp_waitpid_retry(-1, &status, WNOHANG, waitpid)" in child_handler
assert "waitpid(-1, &status, WNOHANG)" not in child_handler
assert "while (waited < 0 && errno == EINTR)" in HEADER
assert "waited = waitpid_fn(child, status, options);" in HEADER
assert "rp_l2tp_waitpid_policy.h" in MAKEFILE
assert "event_sig.o: event_sig.c $(HDRS)" in MAKEFILE

for marker in (
    "test_child_reaper_wait_retries_repeated_eintr",
    "test_child_reaper_preserves_terminal_error",
    "test_child_reaper_rejects_missing_wait_function",
):
    assert marker in TEST

print("rp-l2tp synchronous SIGCHLD child reaper retries EINTR: PASS")
