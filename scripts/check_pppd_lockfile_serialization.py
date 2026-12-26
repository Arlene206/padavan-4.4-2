#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/utils.c").read_text()
HEADER = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/pppd_lockfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_lockfile_serialization.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/pppd-pidfile-io-retry.yml").read_text()
MAKEFILE = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/Makefile.linux").read_text()

assert '#include "pppd_lockfile_policy.h"' in SOURCE
assert "static int\npppd_lockfile_guard_acquire(" in HEADER
assert "open(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600)" in HEADER
assert "flock(fd, LOCK_EX)" in HEADER
assert "opened_status.st_nlink != 1" in HEADER
assert "opened_status.st_uid != geteuid()" in HEADER
assert "lstat(path, &named_status)" in HEADER
assert "named_status.st_ino != opened_status.st_ino" in HEADER

start = SOURCE.index("lock(dev)\n")
end = SOURCE.index("\n/*\n * relock -", start)
lock_body = SOURCE[start:end]
guard_acquire = lock_body.index('pppd_lockfile_guard_acquire(LOCK_DIR "/.pppd-lockfile.guard")')
stale_loop = lock_body.index("while ((fd = open(lock_file, O_EXCL | O_CREAT | O_RDWR, 0644)) < 0)")
stale_unlink = lock_body.index("unlink (lock_file)", stale_loop)
same_pid = lock_body.index("if (pid == getpid())")
same_pid_exit = lock_body.index("goto lockfile_guard_done;", same_pid)
guard_release = lock_body.index("pppd_lockfile_guard_release(guard_fd)")
final_return = lock_body.rindex("return result;")
assert guard_acquire < stale_loop < stale_unlink < guard_release < final_return
assert same_pid < same_pid_exit < guard_release
assert "result = 1;" in lock_body
assert "result = -1;" in lock_body
assert "result = 0;" in lock_body
assert "goto lockfile_guard_done;" in lock_body
assert lock_body.count("pppd_lockfile_guard_acquire(") == 1
assert lock_body.count("pppd_lockfile_guard_release(") == 1
assert "return 1;" not in lock_body
assert "lock_file[0] = 0;\n\treturn -1;" not in lock_body
assert lock_body.index("close(fd);\n    fd = -1;\n    result = 0;") < guard_release
assert 'LOCK_DIR "/.pppd-lockfile.guard"' in lock_body

for test_name in (
    "test_competing_processes_are_serialized",
    "test_guard_rejects_symlinks",
    "test_guard_rejects_hardlinks",
):
    assert test_name in TEST
assert "assert(poll(&event, 1, 150) == 0);" in TEST
assert "assert(poll(&event, 1, 3000) == 1);" in TEST
assert "PPPD device lockfile serialization policy: PASS" in TEST
assert "pppd_lockfile_policy.h" in MAKEFILE

for required in (
    "trunk/user/pppd/ppp-2.4.7/pppd/utils.c",
    "trunk/user/pppd/ppp-2.4.7/pppd/pppd_lockfile_policy.h",
    "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_lockfile_serialization.c",
    "scripts/check_pppd_lockfile_serialization.py",
):
    assert required in WORKFLOW
assert "check_pppd_lockfile_serialization.py" in WORKFLOW
assert "fsanitize=address,undefined" in WORKFLOW

print("PPPD stale device lock serialization production/source contract: PASS")
