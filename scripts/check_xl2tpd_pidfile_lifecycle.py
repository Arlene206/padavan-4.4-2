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
assert "xl2tpd_pidfile_parse_pid(buf, (size_t)l, &previous_pid)" in consider
assert 'xl2tpd_pidfile_owner_matches(' in consider
assert '"/proc"' in consider
assert "kill (pid, 0)" not in consider
assert "Unable to verify pidfile owner" in consider
assert "do {" in consider and "errno == EINTR" in consider

parser_start = POLICY.index("xl2tpd_pidfile_parse_pid(")
identity_start = POLICY.index("xl2tpd_pidfile_process_executable_matches(")
owner_start = POLICY.index("xl2tpd_pidfile_owner_matches(")
assert parser_start < identity_start < owner_start
assert "value > ((unsigned long)INT_MAX - digit) / 10UL" in POLICY
assert "self_status.st_dev == process_status.st_dev" in POLICY
assert "self_status.st_ino == process_status.st_ino" in POLICY
assert "errno == ENOENT || errno == ESRCH" in POLICY

for case in ("test_pidfile_pid_parser", "test_pidfile_live_owner_executable_identity"):
    assert case in TEST
assert "xl2tpd_pidfile_owner_matches(4242, getpid(), proc_root) == 1" in TEST
assert "xl2tpd_pidfile_owner_matches(4243, getpid(), proc_root) == 0" in TEST
assert "xl2tpd_pidfile_owner_matches(4244, getpid(), proc_root) == 0" in TEST

assert "xl2tpd_pidfile_policy.h" in MAKEFILE
assert "xl2tpd.o: xl2tpd_pidfile_policy.h" in MAKEFILE

print("xl2tpd stale PID reuse is checked against the live executable identity: PASS")
