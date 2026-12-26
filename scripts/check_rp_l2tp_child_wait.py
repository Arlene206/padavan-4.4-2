#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIBEVENT = ROOT / "trunk/user/rp-l2tp/rp-l2tp-0.5-rtn/libevent"
SOURCE = (LIBEVENT / "event_sig.c").read_text()
HEADER = (LIBEVENT / "rp_l2tp_waitpid_policy.h").read_text()
MAKEFILE = (LIBEVENT / "Makefile.in").read_text()
TEST = (LIBEVENT / "tests/rp_l2tp_waitpid_policy.c").read_text()
REGISTRATION_HEADER = (LIBEVENT / "rp_l2tp_child_registration_policy.h").read_text()
REGISTRATION_TEST = (LIBEVENT / "tests/rp_l2tp_child_registration_policy.c").read_text()
SYNC_PPPD = (ROOT / "trunk/user/rp-l2tp/rp-l2tp-0.5-rtn/handlers/sync-pppd.c").read_text()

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

assert '#include "rp_l2tp_child_registration_policy.h"' in SYNC_PPPD
assert "if (Event_HandleChildExit(es, pid, slave_exited, sl) < 0)" in SYNC_PPPD
rollback = SYNC_PPPD.split(
    "if (Event_HandleChildExit(es, pid, slave_exited, sl) < 0)", 1
)[1].split("/* Close the slave tty */", 1)[0]
assert "rp_l2tp_abort_unregistered_child(pid, kill, waitpid)" in rollback
assert "close(m_pty)" in rollback and "close(s_pty)" in rollback
assert "free(sl)" in rollback and "return -1" in rollback
assert "kill_fn(child, SIGKILL)" in REGISTRATION_HEADER
assert "rp_l2tp_waitpid_retry(child, &status, 0, waitpid_fn)" in REGISTRATION_HEADER
assert "errno != ESRCH" in REGISTRATION_HEADER
assert "errno == ECHILD" in REGISTRATION_HEADER

for marker in (
    "test_unregistered_child_is_killed_and_reaped",
    "test_already_exited_child_is_still_reaped",
    "test_repeated_eintr_does_not_abandon_child",
    "test_already_reaped_child_is_accepted",
    "test_kill_failure_does_not_enter_a_potentially_blocking_wait",
    "test_invalid_child_and_callbacks_fail_closed",
):
    assert marker in REGISTRATION_TEST

print("rp-l2tp failed child-registration rollback: PASS")
