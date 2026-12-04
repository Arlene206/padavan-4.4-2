#!/usr/bin/env python3
"""Source contract for SSH detached-daemon readiness failure rollback."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text(encoding="utf-8")


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start + len(signature))
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


services = read("trunk/user/rc/src/services.c")
workflow = read(".github/workflows/sshd-start-rollback.yml")
test = read("trunk/user/rc/src/tests/sshd_daemon_policy.c")
policy = read("trunk/user/rc/src/sshd_daemon_policy.h")

start = body(services, "start_sshd_with_mode(int sshd_mode)")
recover = body(services, "sshd_start_failure_recover(int failure_status, const char *phase)")
timeout = start.index("errno = ETIMEDOUT;")
timeout_log = start.index("SSH daemon did not remain running after launch", timeout)
timeout_recovery = start.index(
    'return sshd_start_failure_recover(-1, "readiness timeout");', timeout_log
)
assert timeout < timeout_log < timeout_recovery
assert "PROCESS_PRESENCE_ABSENT);" not in start[timeout_recovery:]
assert 'sshd_start_failure_recover(start_status, "launcher")' in start
assert 'sshd_start_failure_recover(start_status, "initial startup")' in start
assert 'sshd_start_failure_recover(-1, "process inventory")' in start
assert 'sshd_start_failure_recover(start_status, "retry")' in start

# Binary inspection errors must remain UNKNOWN and must not be treated as absence.
name_reader = body(services, "sshd_process_name_read(const char **process_name)")
presence = body(services, "sshd_process_presence(int *scan_error)")
stop = body(services, "stop_sshd(void)")
assert name_reader.count("check_if_file_exist_status(") == 2
assert "sshd_process_name_status(" in name_reader
assert "sshd_process_name_read(&process_name)" in presence
assert "return PROCESS_PRESENCE_UNKNOWN;" in presence
assert "sshd_process_name_read(&process_name)" in stop
assert "cannot inspect daemon binaries" in stop
assert "check_if_file_exist(" not in presence and "check_if_file_exist(" not in stop
assert "sshd_process_name_status" in policy
assert "test_checked_process_name_selection_fails_closed" in test

# Recovery is targeted at the selected SSH daemon and followed by a fresh scan.
assert "stop_sshd()" in recover
assert "sshd_process_presence(&scan_error)" in recover
assert "sshd_failed_start_preserve_running_state(after_stop)" in recover
assert "errno = failure_errno;" in recover
assert "sshd_start_postcondition" in policy
assert "test_detached_start_requires_running_child" in test
assert "test_failed_start_rollback_reports_unconfirmed_absence" in test

for path in (
    ".github/workflows/sshd-start-rollback.yml",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/sshd_daemon_policy.h",
    "trunk/user/rc/src/tests/sshd_daemon_policy.c",
    "scripts/check_sshd_start_rollback.py",
):
    assert workflow.count('"' + path + '"') >= 2, path
assert "Compile and run SSH daemon policy regression" in workflow
assert "python3 scripts/check_sshd_start_rollback.py" in workflow
print("SSHD detached startup timeout performs targeted rollback and rescan: PASS")
