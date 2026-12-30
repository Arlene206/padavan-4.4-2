#!/usr/bin/env python3
from pathlib import Path


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


source = Path("trunk/user/rc/src/watchdog.c").read_text()
probe_wait = body(source, "watchdog_start_probe_wait(unsigned int seconds)")
start_watchdog = body(source, "start_watchdog(void)")
assert '#include "service_start_status.h"' in source


launch = start_watchdog.index('launch_status = eval("/sbin/watchdog");')
launch_errno_capture = start_watchdog.index("launch_errno = errno;", launch)
launch_error_gate = start_watchdog.index("if (launch_status != 0)", launch)
launch_errno_normalize = start_watchdog.index(
    "launch_errno = rc_service_eval_failure_errno(launch_status, launch_errno);",
    launch_error_gate,
)
launch_rollback = start_watchdog.index(
    "watchdog_rollback_failed_start", launch_errno_normalize
)
launch_rollback_end = start_watchdog.index(";", launch_rollback)
launch_rollback_call = "".join(
    start_watchdog[launch_rollback:launch_rollback_end].split()
)
assert launch_rollback_call == (
    'watchdog_rollback_failed_start(launch_status,launch_errno,"launcher")'
)
assert launch < launch_errno_capture < launch_error_gate < launch_errno_normalize < launch_rollback
assert "(launch_status > 0 ? launch_status : EIO)" not in start_watchdog

diagnostic = 'logmessage("watchdog", "watchdog startup probe wait failed'
log_at = probe_wait.index(diagnostic)
errno_before_log = probe_wait.rfind("errno = status;", 0, log_at)
errno_after_log = probe_wait.index("errno = status;", log_at)
return_at = probe_wait.index("return status;", errno_after_log)
assert errno_before_log >= 0, "probe-wait status must be assigned before logging"
assert log_at < errno_after_log < return_at, "probe-wait errno must be restored after logging"
assert probe_wait.count("errno = status;") == 2, "unexpected probe-wait errno assignments"

call_token = "wait_status = watchdog_start_probe_wait("
capture_token = "wait_errno = errno > 0 ? errno : wait_status;"
assert start_watchdog.count(call_token) == 2, "initial and retry waits must both be checked"
assert start_watchdog.count(capture_token) == 2, "both wait failures must capture the restored errno"
assert start_watchdog.count("rc_service_lifecycle_restore_errno(wait_errno);") == 2

search_from = 0
for attempt in range(2):
    call_at = start_watchdog.index(call_token, search_from)
    failure_gate = start_watchdog.index("if (wait_status != 0)", call_at)
    capture_at = start_watchdog.index(capture_token, failure_gate)
    first_diagnostic = start_watchdog.find("logmessage(", failure_gate)
    assert call_at < failure_gate < capture_at, "wait errno must be captured in its failure branch"
    assert first_diagnostic < 0 or capture_at < first_diagnostic, "wait errno capture must precede diagnostics"
    search_from = capture_at + len(capture_token)

print("Watchdog startup wait errno preservation: PASS")
