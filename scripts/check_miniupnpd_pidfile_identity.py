#!/usr/bin/env python3
"""Check that MiniUPnP treats a live PID as duplicate only for its own binary."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DAEMONIZER = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/daemonize.c").read_text()
POLICY = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_pidfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_pidfile_policy_test.c").read_text()

start = DAEMONIZER.index("checkforrunning(const char * fname)")
end = DAEMONIZER.index("\nfailed:", start)
check = DAEMONIZER[start:end]

assert "kill(pid, 0) == 0" in check
identity_call = 'miniupnpd_pidfile_process_executable_matches(pid, "/proc")'
assert identity_call in check
assert check.index("kill(pid, 0) == 0") < check.index(identity_call)
assert "if (executable_match == 1)" in check
assert "if (executable_match == 0)" in check
assert check.index("if (executable_match == 1)") < check.index("if (executable_match == 0)")
assert "Unable to verify executable for MiniUPnP PID" in check

identity_start = POLICY.index("miniupnpd_pidfile_process_executable_matches(pid_t pid")
identity_end = POLICY.index("\nstatic inline int", identity_start)
identity = POLICY[identity_start:identity_end]
assert '"%s/self/exe"' in identity
assert '"%s/%ld/exe"' in identity
assert "self_status.st_dev == process_status.st_dev" in identity
assert "self_status.st_ino == process_status.st_ino" in identity
assert "errno == ENOENT || errno == ESRCH" in identity

assert "test_pidfile_process_executable_identity" in TEST
assert "miniupnpd_pidfile_process_executable_matches(4242, proc_root) == 1" in TEST
assert "miniupnpd_pidfile_process_executable_matches(4243, proc_root) == 0" in TEST
assert "miniupnpd_pidfile_process_executable_matches(4244, proc_root) == 0" in TEST
assert 'miniupnpd_pidfile_process_executable_matches(getpid(), "/proc") == 1' in TEST

print("MiniUPnP stale PID reuse is checked against the live executable identity: PASS")
