#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/getqueue.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lpd_pid_probe_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lpd_pid_probe_policy.c"


def require(condition, message):
    if not condition:
        raise SystemExit("LPRng PID liveness contract: FAIL: " + message)


def body(source, signature):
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
    raise SystemExit("LPRng PID liveness contract: incomplete function " + signature)


source = SOURCE.read_text()
policy = POLICY.read_text()
test = TEST.read_text()

require('#include "lpd_pid_probe_policy.h"' in source,
        "getqueue.c must use the tested PID probe decision")
probe = body(source, "lpd_server_pid_is_alive(pid_t pid)")
guard = probe.index("if (pid <= 0)")
kill = probe.index("kill(pid, 0)")
capture = probe.index("probe_errno = errno", kill)
restore = probe.index("errno = saved_errno", capture)
decision = probe.index("lpd_pid_probe_is_alive(pid, status, probe_errno)", restore)
require(guard < kill < capture < restore < decision,
        "PID probing must reject process-group IDs, capture kill errno and preserve caller errno")

job_printable = body(source, "void Job_printable(")
require(job_printable.count("lpd_server_pid_is_alive((pid_t)n)") == 2 and
        "kill(" not in job_printable,
        "both job and destination status checks must use the permission-aware PID probe")
server_active = body(source, "int Server_active(")
require("lpd_server_pid_is_alive((pid_t)serverpid)" in server_active and
        "kill(" not in server_active,
        "server PID-file status must use the same positive-PID probe")

for token in ("pid <= 0", "probe_status == 0",
              "probe_status < 0 && probe_errno == EPERM"):
    require(token in policy, "shared liveness policy must retain " + token)
for marker in ("test_success_means_alive_even_with_stale_errno",
               "test_permission_denied_still_means_alive",
               "test_disappearance_and_other_errors_are_not_alive",
               "test_only_positive_pid_values_are_accepted"):
    require(marker in test, "PID probe regression must retain " + marker)

print("LPRng PID liveness integration contract: PASS")
