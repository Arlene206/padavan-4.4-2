#!/usr/bin/env python3
"""Check PID 1 and child init session setup fail-closed behavior."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/init"
INIT = (BASE / "init.c").read_text()
POLICY = (BASE / "init_session_policy.h").read_text()
TEST = (BASE / "tests/init_session_policy.c").read_text()


def section(source: str, begin: str, end: str) -> str:
    start = source.index(begin)
    finish = source.index(end, start + len(begin))
    return source[start:finish]


child = section(
    INIT,
    "static pid_t run(const struct init_action *a)",
    "static struct init_action *mark_terminated(pid_t pid)",
)
child_sets = child.index("if (setsid() < 0)")
child_exit = child.index("_exit(EXIT_FAILURE);", child_sets)
child_tty = child.index("if (!open_stdio_to_tty(a->terminal))", child_sets)
assert child_sets < child_exit < child_tty

main = section(
    INIT,
    "int init_main(int argc UNUSED_PARAM, char **argv)",
    "/* Make sure environs is set to something sane */",
)
assert "if (setsid() < 0)" in main
assert "int setsid_error = errno;" in main
assert "pid_t process_id = getpid();" in main
assert "pid_t process_group = getpgrp();" in main
assert "pid_t session_id = getsid(0);" in main
assert "init_setsid_failure_is_tolerable(setsid_error, process_id," in main
assert "errno = setsid_error;" in main
assert 'bb_perror_msg_and_die("setsid");' in main
assert INIT.count("setsid()") == 2

assert "error == EPERM" in POLICY
assert "pid == (pid_t)1" in POLICY
assert "process_group == pid" in POLICY
assert "session_id == pid" in POLICY
for test_name in (
    "test_already_correct_pid1_session_tolerates_eperm",
    "test_non_pid1_process_is_not_tolerated",
    "test_wrong_process_group_is_not_tolerated",
    "test_wrong_session_is_not_tolerated",
    "test_both_session_identities_must_match_pid1",
    "test_other_errors_are_never_tolerated",
):
    assert f"static void {test_name}(void)" in TEST
    assert f"{test_name}();" in TEST

print("BusyBox PID1 setsid fail-closed contract: PASS")
