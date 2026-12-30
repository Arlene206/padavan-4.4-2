#!/usr/bin/env python3
"""Verify RC infosvr daemon restart ordering and notification failure handling."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative):
    return (ROOT / relative).read_text()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    pos = brace
    state = "code"
    while pos < len(source):
        ch = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and nxt == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


services = read("trunk/user/rc/src/services.c")
policy = read("trunk/user/rc/src/infosvr_daemon_policy.h")
test = read("trunk/user/rc/src/tests/infosvr_daemon_policy.c")
lock_header = read("trunk/user/rc/src/infosvr_lifecycle_lock.h")
lock_test = read("trunk/user/rc/src/tests/infosvr_lifecycle_lock.c")
errno_policy = read("trunk/user/rc/src/infosvr_lifecycle_errno_policy.h")
errno_test = read("trunk/user/rc/src/tests/infosvr_lifecycle_errno_policy.c")
header = read("trunk/user/rc/src/rc.h")
dispatcher = read("trunk/user/rc/src/rc.c")
workflow = read(".github/workflows/infosvr-packet-stability.yml")

assert '#include "infosvr_daemon_policy.h"' in services
assert '#include "infosvr_lifecycle_errno_policy.h"' in services
assert "logmessage()/syslog may alter errno" in errno_policy
assert "infosvr_lifecycle_error_status" in errno_policy
assert "infosvr_lifecycle_stop_errno" in errno_policy
assert "infosvr_lifecycle_restore_errno" in errno_policy
assert "simulate_errno_clobbering_log" in errno_test
assert "assert(errno == EACCES)" in errno_test
assert "assert(errno == EIO)" in errno_test
assert "infosvr_lifecycle_stop_errno(-1, EACCES) == EACCES" in errno_test
assert "infosvr_lifecycle_stop_errno(ETIMEDOUT, 0) == ETIMEDOUT" in errno_test
assert "process_state == PROCESS_PRESENCE_ABSENT" in policy
assert "infosvr_start_postcondition" in policy
assert "INFOSVR_START_PROBE_ATTEMPTS 4" in policy

start_wrapper = function_body(services, "start_infosvr(void)")
start_acquire = start_wrapper.index("lock_fd = infosvr_lifecycle_lock_acquire();")
start_operation = start_wrapper.index("status = start_infosvr_unlocked();")
start_release = start_wrapper.index("infosvr_lifecycle_lock_release(lock_fd)")
assert start_acquire < start_operation < start_release
assert "infosvr startup refused: cannot acquire lifecycle lock" in start_wrapper
assert "infosvr startup failed: cannot release lifecycle lock" in start_wrapper
assert start_wrapper.index("infosvr startup refused: cannot acquire lifecycle lock") < start_wrapper.index("infosvr_lifecycle_restore_errno(status)")
assert start_wrapper.index("infosvr_lifecycle_restore_errno(status)") < start_wrapper.index("return status;")
assert start_wrapper.index("infosvr startup failed: cannot release lifecycle lock") < start_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)")
assert start_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)") < start_wrapper.index("return release_errno;")

start_wrapper = function_body(services, "start_infosvr_unlocked(void)")
wrapper_enable_read = start_wrapper.index('"adsc_enable", "1", 0, &enabled')
wrapper_config_failure = start_wrapper.index("if (config_status != 0)", wrapper_enable_read)
wrapper_disabled = start_wrapper.index("if (!enabled)", wrapper_config_failure)
wrapper_launch = start_wrapper.index("return start_infosvr_enabled_unlocked();")
assert wrapper_enable_read < wrapper_config_failure < wrapper_disabled < wrapper_launch
assert "return config_status;" in start_wrapper[wrapper_config_failure:wrapper_disabled]
assert "optional_daemon_start_status(" not in start_wrapper
assert 'nvram_invmatch("adsc_enable", "1")' not in start_wrapper

start = function_body(services, "start_infosvr_enabled_unlocked(void)")
assert "enum infosvr_start_probe_decision probe_decision;" in start
syslog_start = function_body(services, "start_syslogd_unlocked(void)")
assert "infosvr_start_probe_decision" not in syslog_start
assert 'optional_daemon_start_status("infosvr", "infosvr")' in start
assert '"adsc_enable"' not in start
running = start.index("if (start_status > 0)")
unknown = start.index("if (start_status < 0)")
launch_status = start.index('start_status = eval("/usr/sbin/infosvr", IFNAME_BR);')
launch_log = start.index('logmessage("infosvr", "infosvr launch failed (status=%d, errno=%d)",')
launch_return = start.index('return optional_daemon_rollback_failed_start("infosvr", -1, start_errno);', launch_log)
launch_failure_start = start.index("if (start_status != 0)", launch_status)
launch_failure_end = start.index("\n\t}", launch_failure_start)
launch_failure = start[launch_failure_start:launch_failure_end]
assert running < unknown < launch_status < launch_log < launch_return
assert "if (start_status != 0)" in start
assert 'optional_daemon_rollback_failed_start("infosvr", -1, start_errno)' in launch_failure
assert "start_errno = rc_service_eval_failure_errno(start_status, errno);" in launch_failure
assert "rc_service_start_failure_errno(start_status, errno);" not in launch_failure
assert "start_status, start_errno);" in launch_failure
assert "return start_status;" not in launch_failure
postcondition = function_body(policy, "infosvr_start_postcondition(")
assert "if (launch_status != 0)" in postcondition
assert "return -1;" in postcondition
assert "return launch_status;" not in postcondition
assert "test_start_normalizes_launcher_failure_for_pid1" in test
assert 'service_start_probe_wait("infosvr", INFOSVR_START_INITIAL_WAIT_SECONDS)' in start
assert 'service_start_probe_wait("infosvr", INFOSVR_START_RETRY_WAIT_SECONDS)' in start
assert "for (attempt = 0; attempt < INFOSVR_START_PROBE_ATTEMPTS; attempt++)" in start
assert 'process_state = optional_daemon_presence("infosvr", &scan_error);' in start
assert "infosvr_start_probe_decide(" in start
assert "probe_decision == INFOSVR_START_PROBE_READY" in start
assert "probe_decision == INFOSVR_START_PROBE_ABORT" in start
assert "probe_decision == INFOSVR_START_PROBE_RETRY" in start
probe_decide = function_body(policy, "infosvr_start_probe_decide(")
assert "infosvr_start_postcondition(launch_status, state)" in probe_decide
assert "state == PROCESS_PRESENCE_ABSENT" in probe_decide
assert "state == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN" in probe_decide
assert "errno = state == PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ?" in probe_decide
assert "errno = ETIMEDOUT;" in start
assert start.index('eval("/usr/sbin/infosvr", IFNAME_BR);') < start.index('service_start_probe_wait("infosvr", INFOSVR_START_INITIAL_WAIT_SECONDS)')
stop_wrapper = function_body(services, "stop_infosvr(void)")
stop_acquire = stop_wrapper.index("lock_fd = infosvr_lifecycle_lock_acquire();")
stop_clear_errno = stop_wrapper.index("errno = 0;", stop_acquire)
stop_operation = stop_wrapper.index("status = stop_infosvr_unlocked();")
stop_errno_capture = stop_wrapper.index("saved_errno = infosvr_lifecycle_stop_errno(status, errno);")
stop_release = stop_wrapper.index("infosvr_lifecycle_lock_release(lock_fd)")
stop_errno_restore = stop_wrapper.index("infosvr_lifecycle_restore_errno(saved_errno);")
assert stop_acquire < stop_clear_errno < stop_operation < stop_errno_capture < stop_release < stop_errno_restore
assert "saved_errno = errno;" not in stop_wrapper
assert "infosvr stop refused: cannot acquire lifecycle lock" in stop_wrapper
assert stop_wrapper.index("infosvr stop refused: cannot acquire lifecycle lock") < stop_wrapper.index("infosvr_lifecycle_restore_errno(status)")
assert stop_wrapper.index("infosvr_lifecycle_restore_errno(status)") < stop_wrapper.index("return -1;")
assert stop_wrapper.index("infosvr stop failed: cannot release lifecycle lock") < stop_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)")
assert stop_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)") < stop_wrapper.index("return -1;", stop_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)"))

stop = function_body(services, "stop_infosvr_unlocked(void)")
assert "return kill_services(svcs, 3, 1);" in stop

restart_wrapper = function_body(services, "restart_infosvr(void)")
restart_acquire = restart_wrapper.index("lock_fd = infosvr_lifecycle_lock_acquire();")
restart_operation = restart_wrapper.index("status = restart_infosvr_unlocked();")
restart_release = restart_wrapper.index("infosvr_lifecycle_lock_release(lock_fd)")
assert restart_acquire < restart_operation < restart_release
assert restart_wrapper.index("infosvr restart refused: cannot acquire lifecycle lock") < restart_wrapper.index("infosvr_lifecycle_restore_errno(status)")
assert restart_wrapper.index("infosvr_lifecycle_restore_errno(status)") < restart_wrapper.index("return -1;")
assert restart_wrapper.index("infosvr restart failed: cannot release lifecycle lock") < restart_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)")
assert restart_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)") < restart_wrapper.index("return -1;", restart_wrapper.index("infosvr_lifecycle_restore_errno(release_errno)"))

restart = function_body(services, "restart_infosvr_unlocked(void)")
config_read = restart.index('"adsc_enable", "1", 0, &enabled')
config_failure = restart.index("if (config_status != 0)", config_read)
stop_errno_reset = restart.rindex("errno = 0;", 0, restart.index("stop_status = stop_infosvr_unlocked();"))
stop_call = restart.index("stop_status = stop_infosvr_unlocked();")
stop_errno_capture = restart.index(
    "stop_errno = infosvr_lifecycle_stop_errno(stop_status, errno);", stop_call
)
presence_check = restart.index('process_state = process_inventory_scan("infosvr", &snapshot);')
gate = restart.index("infosvr_restart_can_start(stop_status, process_state)")
stop_error = restart.index("if (stop_status != 0)", gate)
stop_return = restart.index("return stop_status;", stop_error)
busy_errno = restart.index("errno = EBUSY;", stop_return)
failure = restart.index("return -1;", busy_errno)
snapshot_release = restart.index("process_snapshot_release(&snapshot);", failure)
stop_diagnostic = restart.index(
    'logmessage(LOGNAME, "infosvr stop command reported status=',
    snapshot_release,
)
disabled = restart.index("if (!enabled)", stop_diagnostic)
disabled_return = restart.index("return stop_status;", disabled)
launch = restart.index("return start_infosvr_enabled_unlocked();", disabled_return)
assert config_read < config_failure < stop_errno_reset < stop_call < stop_errno_capture < presence_check < gate < stop_error < stop_return < busy_errno < failure < snapshot_release < stop_diagnostic < disabled < disabled_return < launch
assert restart[stop_errno_reset:stop_call].strip() == "errno = 0;"
assert "stop_errno > 0" in restart
assert "stop_errno = errno;" not in restart
assert "infosvr_lifecycle_stop_errno(stop_status, errno)" in restart
assert "test_restart_stop_failure_restores_normalized_errno" in errno_test
assert "test_restart_stop_failure_restores_normalized_errno();" in errno_test
assert "complete process inventory confirms absence" in restart
assert "return start_infosvr_unlocked();" not in restart
assert "refusing infosvr restart: previous daemon absence is unconfirmed" in restart
assert "process_state == PROCESS_PRESENCE_UNKNOWN" in restart
assert "scan_error > 0 ? scan_error : EIO" in restart
assert restart.count("service_nvram_match_status(") == 1
assert "process_snapshot_release(&snapshot);" in restart


for token in ("O_NOFOLLOW", "O_CLOEXEC", "F_SETLK",
              "st_nlink != 1", "st_uid != geteuid()", "st_mode & 077",
              "service_wait_seconds(1)", "rc_lifecycle_lock_retry_interrupted"):
    assert token in lock_header
assert "Keep this inode stable" in lock_header
for marker in ("test_rejects_symlink", "test_rejects_hard_link",
               "test_serializes_processes_and_reports_timeout"):
    assert marker in lock_test

assert "int stop_infosvr(void);" in header
assert "int restart_infosvr(void);" in header
event = dispatcher.split(
    "else if (strcmp(entry->d_name, RCN_RESTART_ADSC) == 0)", 1
)[1].split("else if", 1)[0]
assert "action_result = rc_notify_merge_action_result(action_result, restart_infosvr());" in event
assert "if (action_result < 0)" in dispatcher
assert "completion marker retained" in dispatcher

for marker in (
    "test_failed_stop_does_not_override_confirmed_absence",
    "test_remaining_process_blocks_replacement",
    "test_unknown_inventory_blocks_replacement",
    "test_confirmed_absence_allows_start",
    "test_start_requires_running_postcondition",
    "test_start_normalizes_launcher_failure_for_pid1",
    "test_start_probe_retries_transient_proc_identity_races",
    "infosvr tri-state stop-before-start and daemon-start postcondition policy: PASS",
):
    assert marker in test, marker

paths = (
    "scripts/check_infosvr_lifecycle.py",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/infosvr_lifecycle_lock.h",
    "trunk/user/rc/src/tests/infosvr_lifecycle_lock.c",
    "trunk/user/rc/src/infosvr_lifecycle_errno_policy.h",
    "trunk/user/rc/src/tests/infosvr_lifecycle_errno_policy.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/infosvr_daemon_policy.h",
    "trunk/user/rc/src/tests/infosvr_daemon_policy.c",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path

print("RC infosvr stop-before-start and notification failure contracts: PASS")
