#!/usr/bin/env python3
"""Check that xl2tpd does not confuse an unrelated reused PID with itself."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/xl2tpd/src/xl2tpd.c").read_text()
POLICY = (ROOT / "trunk/user/xl2tpd/src/xl2tpd_pidfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/xl2tpd/src/tests/xl2tpd_pidfile_policy.c").read_text()
MAKEFILE = (ROOT / "trunk/user/xl2tpd/src/Makefile").read_text()

start = SOURCE.index("static void consider_pidfile()")
end = SOURCE.index("static void open_controlfd()", start)
consider = SOURCE[start:end]

assert '#include "xl2tpd_pidfile_policy.h"' in SOURCE
assert 'O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC' in consider
assert 'xl2tpd_pidfile_open_error_is_missing(saved_errno)' in consider
assert 'xl2tpd_pidfile_fd_is_regular_file(i)' in consider
assert 'read(i, buf + used, sizeof(buf) - 1 - used)' in consider
assert 'xl2tpd_pidfile_parse_pid(buf, used, &previous_pid) != 0' in consider
assert "Malformed pid file" in consider
assert 'xl2tpd_pidfile_owner_matches(' in consider
assert '"/proc"' in consider
assert "kill (pid, 0)" not in consider
assert "Unable to verify pidfile owner" in consider
assert "while (used < sizeof(buf) - 1)" in consider and "errno == EINTR" in consider

parser_start = POLICY.index("xl2tpd_pidfile_parse_pid(")
identity_start = POLICY.index("xl2tpd_pidfile_process_executable_matches(")
owner_start = POLICY.index("xl2tpd_pidfile_owner_matches(")
assert parser_start < identity_start < owner_start
assert "value > ((unsigned long)INT_MAX - digit) / 10UL" in POLICY
assert "self_status.st_dev == process_status.st_dev" in POLICY
assert "self_status.st_ino == process_status.st_ino" in POLICY
assert "errno == ENOENT || errno == ESRCH" in POLICY
assert "xl2tpd_pidfile_open_error_is_missing(int error_number)" in POLICY
assert "xl2tpd_pidfile_fd_is_regular_file(int fd)" in POLICY

for case in ("test_pidfile_pid_parser", "test_pidfile_live_owner_executable_identity",
             "test_pidfile_open_and_descriptor_policy"):
    assert case in TEST
assert "xl2tpd_pidfile_owner_matches(4242, getpid(), proc_root) == 1" in TEST
assert "xl2tpd_pidfile_owner_matches(4243, getpid(), proc_root) == 0" in TEST
assert "xl2tpd_pidfile_owner_matches(4244, getpid(), proc_root) == 0" in TEST
assert "xl2tpd_pidfile_open_error_is_missing(EACCES) == 0" in TEST
assert "xl2tpd_pidfile_fd_is_regular_file(pipe_fds[0]) == -1" in TEST

assert "xl2tpd_pidfile_policy.h" in MAKEFILE
assert "xl2tpd.o: xl2tpd_pidfile_policy.h" in MAKEFILE

print("xl2tpd stale PID reuse is checked against the live executable identity: PASS")
