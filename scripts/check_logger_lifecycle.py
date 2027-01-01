#!/usr/bin/env python3
"""Structural regression for serialized syslogd/klogd lifecycle operations."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
services = (SRC / "services.c").read_text()
lock = (SRC / "logger_lifecycle_lock.h").read_text()
test = (SRC / "tests/logger_lifecycle_lock.c").read_text()
workflow = (ROOT / ".github/workflows/logger-lifecycle-stability.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    state = "code"
    escaped = False
    pos = brace
    while pos < len(source):
        char = source[pos]
        following = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if char == "/" and following == "*":
                state = "comment"
                pos += 2
                continue
            if char == "/" and following == "/":
                state = "line"
                pos += 2
                continue
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state == "comment":
            if char == "*" and following == "/":
                state = "code"
                pos += 2
                continue
        elif state == "line":
            if char == "\n":
                state = "code"
        else:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)

assert '#include "logger_lifecycle_lock.h"' in services
finish = body(services, "logger_lifecycle_lock_finish(int lock_fd, int status, const char *operation)")
assert "logger_lifecycle_lock_release(lock_fd)" in finish and "if (status == 0)" in finish
stop_finish = body(services, "logger_lifecycle_stop_lock_finish(int lock_fd, int status, int operation_errno,")
assert "rc_service_stop_failure_errno(status, operation_errno)" in stop_finish
assert "logger_lifecycle_lock_release(lock_fd)" in stop_finish
assert "rc_service_lifecycle_restore_errno(saved_errno)" in stop_finish

for public, internal in (
    ("start_syslogd(void)", "start_syslogd_unlocked()"),
    ("start_klogd(void)", "start_klogd_unlocked()"),
):
    wrapper = body(services, public)
    assert "logger_lifecycle_lock_acquire()" in wrapper
    assert internal in wrapper and "logger_lifecycle_lock_finish(" in wrapper

for public, internal in (
    ("stop_syslogd(void)", "stop_syslogd_unlocked()"),
    ("stop_klogd(void)", "stop_klogd_unlocked()"),
):
    wrapper = body(services, public)
    compact = "".join(wrapper.split())
    assert "errno=0;" in compact
    assert internal in wrapper
    assert "stop_errno=errno;" in compact
    assert "logger_lifecycle_stop_lock_finish(" in wrapper
    assert "rc_service_stop_failure_errno(status,operation_errno)" not in compact
    assert compact.index("errno=0;") < compact.index(internal) < compact.index("stop_errno=errno;")
    assert compact.index("stop_errno=errno;") < compact.index("logger_lifecycle_stop_lock_finish(")

for public in ("start_logger(int showinfo)", "stop_logger(void)"):
    wrapper = body(services, public)
    lock_errno = wrapper.index("errno = lock_status;")
    lock_log = wrapper.index("logmessage(", lock_errno)
    lock_restore = wrapper.index(
        "rc_service_lifecycle_restore_errno(lock_status);", lock_log
    )
    lock_return = wrapper.index("return lock_status;", lock_restore)
    assert lock_errno < lock_log < lock_restore < lock_return, public

start = body(services, "start_logger(int showinfo)")
assert "logger_lifecycle_lock_acquire()" in start
assert "start_syslogd_unlocked()" in start and "start_klogd_unlocked()" in start
assert "start_syslogd()" not in start and "start_klogd()" not in start
assert "service_wait_microseconds(300000U)" in start
assert start.index("start_syslogd_unlocked()") < start.index("service_wait_microseconds(300000U)") < start.index("start_klogd_unlocked()")
start_compact = "".join(start.split())
assert "errno=0;syslog_status=start_syslogd_unlocked();syslog_errno=errno;" in start_compact
assert "errno=0;settle_status=service_wait_microseconds(300000U);settle_errno=errno;" in start_compact
assert "errno=0;klog_status=start_klogd_unlocked();klog_errno=errno;" in start_compact
assert ("status=rc_logger_start_status_with_errno(syslog_status,syslog_errno,"
        "settle_status,settle_errno,klog_status,klog_errno,&status_errno);") in start_compact
assert "if(status!=0)errno=status_errno;" in start_compact
assert start.index("syslog_errno = errno;") < start.index("service_wait_microseconds(300000U)")
assert start.index("service_wait_microseconds(300000U)") < start.index("klog_status = start_klogd_unlocked();")
assert start.index("klog_errno = errno;") < start.index("rc_logger_start_status_with_errno(")
assert 'logger_lifecycle_lock_finish(lock_fd, status, "start logger")' in start

stop = body(services, "stop_logger(void)")
stop_internal = body(services, "stop_logger_unlocked(void)")
assert "logger_lifecycle_lock_acquire()" in stop and "stop_logger_unlocked()" in stop
assert 'logger_lifecycle_lock_finish(lock_fd, status, "stop logger")' in stop
assert 'kill_services(svcs, 3, 1)' in stop_internal
assert '"klogd"' in stop_internal and '"syslogd"' in stop_internal

for token in ("O_NOFOLLOW", "O_CLOEXEC", "st.st_nlink != 1", "(st.st_mode & 077) != 0",
              "fcntl(fd, F_SETLK, &lock)",
              '#define LOGGER_LIFECYCLE_LOCK_DIRECTORY "/var/lock/rc-logger"',
              '#define LOGGER_LIFECYCLE_LOCK_FILE LOGGER_LIFECYCLE_LOCK_DIRECTORY "/lifecycle.lock"'):
    assert token in lock, "logger lifecycle lock invariant missing: " + token

prepare = body(lock, "logger_lifecycle_lock_prepare_directory_path(const char *parent_path,")
assert "stat(parent_path, &parent_st)" in prepare
assert "S_ISVTX" in prepare and "S_IWOTH" in prepare
assert "mkdir(directory_path, S_IRWXU)" in prepare
assert "lstat(directory_path, &directory_st)" in prepare
assert "(directory_st.st_mode & 07777) != 0700" in prepare
acquire = body(lock, "logger_lifecycle_lock_acquire(void)")
assert "logger_lifecycle_lock_prepare_directory_path(" in acquire
assert '"/var/lock"' in acquire and "LOGGER_LIFECYCLE_LOCK_DIRECTORY" in acquire

for token in ("test_rejects_symlink", "test_rejects_hard_link",
              "test_serializes_processes_and_preserves_inode",
              "test_private_lock_directory_requires_sticky_parent",
              "errno != EBUSY", "token == 'T'", "token == 'L'"):
    assert token in test, "logger lock regression missing: " + token

paths = (
    ".github/workflows/logger-lifecycle-stability.yml",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/logger_lifecycle_lock.h",
    "trunk/user/rc/src/tests/logger_lifecycle_lock.c",
    "scripts/check_logger_lifecycle.py",
    "trunk/user/rc/src/logger_start_policy.h",
    "trunk/user/rc/src/tests/logger_start_policy.c",
)
head = workflow.split("jobs:", 1)[0]
push, pr = head.split("  pull_request:", 1)
for path in paths:
    entry = '      - "' + path + '"'
    assert push.count(entry) == 1, "logger push path missing/duplicated: " + path
    assert pr.count(entry) == 1, "logger PR path missing/duplicated: " + path

# XY-C1 is push-triggered (not pull_request-triggered); its single path
# filter intentionally lists source paths across several subsystem groups.
for path in ("trunk/user/rc/src/services.c", "trunk/user/rc/src/logger_lifecycle_lock.h"):
    entry = '      - "' + path + '"'
    assert xy_workflow.count(entry) >= 1, "XY-C1 push trigger missing: " + path

print("Logger daemon lifecycle serialization, launch order, lock integrity and firmware triggers: PASS")
