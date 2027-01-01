#!/usr/bin/env python3
"""Source and call-path contract for telnetd lifecycle serialization."""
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
                state = "comment"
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
        elif state == "comment" and ch == "*" and nxt == "/":
            state = "code"
            pos += 1
        pos += 1
    raise AssertionError("unterminated function: " + signature)


services = read("trunk/user/rc/src/services.c")
dispatcher = read("trunk/user/rc/src/rc.c")
header = read("trunk/user/rc/src/rc.h")
lock = read("trunk/user/rc/src/telnetd_lifecycle_lock.h")
lock_test = read("trunk/user/rc/src/tests/telnetd_lifecycle_lock.c")
workflow = read(".github/workflows/telnetd-lifecycle-stability.yml")

assert '#include "telnetd_lifecycle_lock.h"' in services
assert '#include "process_presence_start_policy.h"' in services

stop_internal = function_body(services, "stop_telnetd_unlocked(void)")
assert 'kill_services(svcs, 3, 1)' in stop_internal
recover = function_body(
    services, "telnetd_start_failure_recover(int failure_status, int failure_errno, const char *phase)"
)
recover_stop = function_body(services, "telnetd_start_rollback_stop(void *context)")
recover_scan = function_body(services, "telnetd_start_rollback_scan(void *context, int *scan_error)")
recover_wait = function_body(services, "telnetd_start_rollback_wait(void *context, unsigned int seconds)")
assert "detached_daemon_start_rollback_with_grace_ops(" in recover
assert "telnetd_start_rollback_stop" in recover
assert "telnetd_start_rollback_scan" in recover
assert "telnetd_start_rollback_wait" in recover
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in recover
assert "3U" in recover
assert "detached_daemon_start_rollback_with_ops(" not in recover
assert "return stop_telnetd_unlocked();" in recover_stop
assert 'optional_daemon_presence("telnetd", scan_error)' in recover_scan
assert "return service_wait_seconds(seconds);" in recover_wait
assert "stop_telnetd()" not in recover
assert "errno = saved_errno;" in recover
assert "int failure_errno =" not in recover

start = function_body(services, "start_telnetd_unlocked(void)\n{")
launch = start.index('start_status = eval("telnetd");')
launch_reset = start.rindex("errno = 0;", 0, launch)
launch_capture = start.index("failure_errno = rc_service_eval_failure_errno(start_status, errno);", launch)
launch_log = start.index('logmessage(LOGNAME, "telnetd launcher failed', launch)
launch_recovery = start.index(
    'return telnetd_start_failure_recover(failure_errno, failure_errno, "launcher");',
    launch_log
)
wait = start.index('service_start_probe_wait("telnetd", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS)')
assert launch_reset < launch < launch_capture < launch_log < launch_recovery < wait
assert "rc_service_eval_failure_errno(start_status, errno)" in start
assert "process_presence_start_postcondition(start_status, process_state)" in start
assert "process_presence_start_retryable_unknown(process_state, failure_errno)" in start
timeout = start.index("failure_errno = ETIMEDOUT;")
timeout_log = start.index("telnetd daemon did not remain running after launch", timeout)
timeout_recovery = start.index(
    'return telnetd_start_failure_recover(-1, failure_errno, "readiness timeout");',
    timeout_log
)
assert timeout < timeout_log < timeout_recovery
assert "PROCESS_PRESENCE_ABSENT);" not in start[timeout_recovery:]

run_internal = function_body(services, "run_telnetd_unlocked(void)")
assert "errno = 0;" in run_internal
stop = run_internal.index("stop_status = stop_telnetd_unlocked();")
capture = run_internal.index("stop_errno = rc_service_start_failure_errno(stop_status, errno);")
gate = run_internal.index("if (stop_status != 0)")
diagnostic = run_internal.index("manual restart aborted")
restore = run_internal.index("rc_service_lifecycle_restore_errno(stop_errno);")
failed_return = run_internal.index("return stop_status;", restore)
launch = run_internal.index("return start_telnetd_unlocked();")
assert stop < gate < capture < diagnostic < restore < failed_return < launch
assert "manual restart aborted" in run_internal

protected_listener_functions = (
    ("start_httpd_locked(int restart_fw)", "HTTPD"),
    ("start_telnetd_unlocked(void)\n{", "telnetd"),
    ("start_sshd_with_mode(int sshd_mode, int binary_preflight_done)", "SSH"),
    ("start_ss(void)", "Shadowsocks"),
    ("restart_ss(void)", "Shadowsocks"),
    ("start_ttyd_with_mode(int ttyd_mode)", "ttyd"),
    ("restart_ttyd(void)", "ttyd"),
    ("start_vlmcsd_with_mode(int enabled)", "vlmcsd"),
    ("start_iperf3_with_mode(int enabled)", "iperf3"),
    ("start_dnsforwarder(void)", "DNS Forwarder"),
    ("restart_dnsforwarder(void)", "DNS Forwarder"),
    ("start_adguardhome(void)", "AdGuardHome"),
    ("restart_adguardhome(void)", "AdGuardHome"),
    ("start_aldriver(void)", "AliyunDrive WebDAV"),
    ("restart_aldriver(void)", "AliyunDrive WebDAV"),
)
for signature, service_name in protected_listener_functions:
    body = function_body(services, signature)
    gate_call = 'services_protected_listener_start_status("' + service_name + '")'
    assert gate_call in body, "protected listener start gate missing: " + signature

restore_start = function_body(services, "start_ss_for_firmware_restore(void)")
restore_start_compact = "".join(restore_start.split())
restore_gate = restore_start_compact.index(
    'services_protected_listener_start_status("Shadowsocks");'
)
restore_deny = restore_start_compact.index("if(status!=0)returnstatus;")
restore_launch = restore_start_compact.index(
    'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start-for-firmware-restore");'
)
assert 'eval("/usr/bin/shadowsocks.sh","start-for-firmware-restore")' not in restore_start_compact
assert "start-for-firmware-restore" in restore_start
assert restore_gate < restore_deny < restore_launch

gate_helper = function_body(
    services, "services_protected_listener_start_status(const char *service_name)"
)
assert "get_ap_mode_status(&is_ap_mode)" in gate_helper
assert "firewall_startup_policy_protected_listener_live_start_status(" in gate_helper
assert "protected_listeners_boot_start_allowed" in gate_helper
assert "firewall_startup_policy_runtime_listener_mode_state_matches(" in gate_helper
assert "errno = status;" in gate_helper
assert "test_protected_listener_live_mode_gate_requires_containment" in read(
    "trunk/user/rc/src/tests/firewall_startup_policy.c"
)

firmware_adguard = function_body(
    dispatcher, "firmware_update_start_adguardhome(void)"
)
assert "return start_adguardhome();" in firmware_adguard
assert 'eval("/usr/bin/adguardhome.sh", "start")' not in firmware_adguard

firmware_aldriver = function_body(
    dispatcher, "firmware_update_start_aldriver(void)"
)
assert "start_status = start_aldriver();" in firmware_aldriver
assert 'system("/usr/bin/aliyundrive-webdav.sh start")' not in firmware_aldriver

finish = function_body(
    services, "telnetd_lifecycle_lock_finish(int lock_fd, int status, const char *operation)"
)
assert "telnetd_lifecycle_lock_release(lock_fd)" in finish
assert "cannot release lifecycle lock" in finish
assert finish.index("logmessage(") < finish.index("rc_service_lifecycle_restore_errno(release_errno)") < finish.index("return -1;")
for public, internal in (
    ("start_telnetd(void)", "start_telnetd_unlocked()"),
    ("run_telnetd(void)", "run_telnetd_unlocked()"),
):
    body = function_body(services, public)
    assert "telnetd_lifecycle_lock_acquire()" in body
    assert internal in body
    assert "telnetd_lifecycle_lock_finish(" in body
    lock_fail = body.index("if (lock_fd < 0)")
    lock_log = body.index("logmessage(", lock_fail)
    lock_restore = body.index("rc_service_lifecycle_restore_errno(lock_status)", lock_log)
    lock_return = body.index("return -1;", lock_restore)
    assert lock_log < lock_restore < lock_return

stop_finish = function_body(
    services, "telnetd_stop_lifecycle_lock_finish(int lock_fd, int status, int operation_errno)"
)
assert "rc_service_stop_failure_errno(status, operation_errno)" in stop_finish
assert "telnetd_lifecycle_lock_release(lock_fd)" in stop_finish
assert "rc_service_lifecycle_restore_errno(saved_errno)" in stop_finish

stop_public = function_body(services, "stop_telnetd(void)")
stop_compact = "".join(stop_public.split())
assert "errno=0;" in stop_compact
assert "status=stop_telnetd_unlocked();" in stop_compact
assert "stop_errno=errno;" in stop_compact
assert "telnetd_stop_lifecycle_lock_finish(lock_fd,status,stop_errno)" in stop_compact
assert stop_compact.index("errno=0;") < stop_compact.index("status=stop_telnetd_unlocked();")
assert stop_compact.index("status=stop_telnetd_unlocked();") < stop_compact.index("stop_errno=errno;")
assert stop_compact.index("stop_errno=errno;") < stop_compact.index("telnetd_stop_lifecycle_lock_finish(")

assert 'TELNETD_LIFECYCLE_LOCK_FILE "/tmp/.telnetd.lifecycle.lock"' in lock
assert "O_NOFOLLOW | O_CLOEXEC" in lock
assert "st.st_nlink != 1" in lock
assert "fchmod(fd, S_IRUSR | S_IWUSR)" in lock
for marker in (
    "test_rejects_symlink",
    "test_rejects_hard_link",
    "test_serializes_processes_and_reports_timeout",
    "test_stop_failure_errno_policy",
    "rc_service_stop_failure_errno(-1, 0) == EIO",
    "telnetd lifecycle lock regression: PASS",
):
    assert marker in lock_test

notify = dispatcher.split(
    'else if (strcmp(entry->d_name, RCN_RESTART_TELNETD) == 0)', 1
)[1].split("#if defined(APP_SSHD)", 1)[0]
assert "run_telnetd()" in notify
assert "stop_telnetd()" not in notify
assert "start_telnetd()" not in notify

assert "int stop_telnetd(void);" in header
assert "int start_telnetd(void);" in header
assert "int run_telnetd(void);" in header
command = dispatcher.split('else if (!strcmp(base, "run_telnetd"))', 1)[1]
assert "notify_rc_status(RCN_RESTART_TELNETD)" in command
assert "run_telnetd()" not in command

filters = workflow.split("jobs:", 1)[0]
push, pull = filters.split("  pull_request:", 1)
for path in (
    ".github/workflows/telnetd-lifecycle-stability.yml",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/telnetd_lifecycle_lock.h",
    "trunk/user/rc/src/tests/telnetd_lifecycle_lock.c",
    "scripts/check_telnetd_lifecycle.py",
):
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, "push path: " + path
    assert pull.count(quoted) == 1, "pull_request path: " + path

print("telnetd cross-process lifecycle serialization and RC dispatch: PASS")
