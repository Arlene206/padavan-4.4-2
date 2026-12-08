#!/usr/bin/env python3
"""Check BusyBox callers fail closed when procfs PID enumeration is incomplete."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
KILL = (BB / "procps/kill.c").read_text()
PIDOF = (BB / "procps/pidof.c").read_text()
BOOTCHARTD = (BB / "init/bootchartd.c").read_text()
HALT = (BB / "init/halt.c").read_text()
SESTATUS = (BB / "selinux/sestatus.c").read_text()
FIND_PID = (BB / "libbb/find_pid_by_name.c").read_text()
API = (BB / "include/libbb.h").read_text()
POLICY = (BB / "include/procps_pidlist_policy.h").read_text()
TEST = (BB / "libbb/tests/procps_pidlist_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/busybox-procps-stat-regression.yml").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"BusyBox procps PID-list contract: FAIL: {message}")


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


find_pid = body(FIND_PID, "pid_t* FAST_FUNC find_pid_by_name(")
require("if (errno != 0)" in find_pid and "return NULL;" in find_pid,
        "find_pid_by_name must preserve NULL for an incomplete procfs scan")
require("Returns NULL when procfs enumeration fails" in API,
        "the API declaration must document the nullable result")

kill_main = body(KILL, "int kill_main(")
killall5 = body(kill_main, "if (killall5)")
while_pos = killall5.index("while ((p = procps_scan(")
scan_error_pos = killall5.index("if (errno != 0)", while_pos)
resume_pos = killall5.index("resume:", scan_error_pos)
continue_pos = killall5.index("kill(-1, SIGCONT)", resume_pos)
report_pos = killall5.index('bb_perror_msg("process scan failed")', continue_pos)
require(killall5.index("errno = 0;") < while_pos < scan_error_pos < resume_pos,
        "killall5 must distinguish incomplete procfs enumeration from normal EOF")
require(continue_pos < report_pos and "return 1;" in killall5[report_pos:],
        "killall5 must resume processes before returning a scan error")

killall = body(kill_main, "if (killall)")
scan_pos = killall.index("find_pid_by_name(arg)")
classify_pos = killall.index("procps_pidlist_result(pidList)", scan_pos)
error_pos = killall.index("PROCPS_PIDLIST_SCAN_ERROR", classify_pos)
empty_pos = killall.index("PROCPS_PIDLIST_EMPTY", error_pos)
iterate_pos = killall.index("for (pl = pidList", empty_pos)
require(scan_pos < classify_pos < error_pos < empty_pos < iterate_pos,
        "killall must classify NULL before dereferencing a PID list")
require('bb_perror_msg("%s: process scan failed", arg)' in killall,
        "killall must distinguish scan errors from no matching processes")

pidof = body(PIDOF, "int pidof_main(")
pidof_scan = pidof.index("find_pid_by_name(*argv)")
pidof_guard = pidof.index("PROCPS_PIDLIST_SCAN_ERROR", pidof_scan)
pidof_reverse = pidof.index("pidlist_reverse(pidList)", pidof_guard)
require(pidof_scan < pidof_guard < pidof_reverse,
        "pidof must guard the nullable list before reversing or iterating")
require("scan_failed ? EXIT_FAILURE : first" in pidof,
        "pidof must report incomplete enumeration as failure")

boot_scan = BOOTCHARTD.index('find_pid_by_name("bootchartd")')
boot_guard = BOOTCHARTD.index("if (!pidList)", boot_scan)
boot_use = BOOTCHARTD.index("for (pid = pidList", boot_guard)
require(boot_scan < boot_guard < boot_use and
        'bb_perror_msg_and_die("can\'t scan bootchartd processes")' in BOOTCHARTD,
        "bootchartd stop must not dereference an incomplete PID list")

halt_scan = HALT.index('find_pid_by_name("linuxrc")')
halt_guard = HALT.index("if (!pidlist)", halt_scan)
halt_use = HALT.index("if (pidlist[0] > 0)", halt_guard)
require(halt_scan < halt_guard < halt_use and
        'bb_perror_msg_and_die("can\'t scan for linuxrc")' in HALT,
        "halt must fail closed instead of treating an unknown linuxrc scan as absent")

se_scan = SESTATUS.index("find_pid_by_name(bb_basename(pc[i]))")
se_guard = SESTATUS.index("if (!pidList)", se_scan)
se_use = SESTATUS.index("if (pidList[0] > 0", se_guard)
require(se_scan < se_guard < se_use and
        'bb_perror_msg("can\'t scan process list for %s", pc[i])' in SESTATUS,
        "sestatus must report and skip an incomplete process list")

for token in (
    "PROCPS_PIDLIST_SCAN_ERROR = -1",
    "PROCPS_PIDLIST_EMPTY = 0",
    "PROCPS_PIDLIST_FOUND = 1",
    "if (!pid_list)",
    "pid_list[0] == 0",
):
    require(token in POLICY, f"result policy must retain {token}")
require("test_scan_error_is_not_an_empty_result" in TEST and
        "procps_pidlist_result(NULL)" in TEST and
        "procps_pidlist_result(empty)" in TEST and
        "procps_pidlist_result(matches)" in TEST,
        "host regression must distinguish error, empty and populated lists")

push_paths = WORKFLOW.split("  push:", 1)[1].split("  pull_request:", 1)[0]
pr_paths = WORKFLOW.split("  pull_request:", 1)[1].split("  workflow_dispatch:", 1)[0]
required_paths = (
    ".github/workflows/busybox-procps-stat-regression.yml",
    "scripts/check_busybox_pidlist_scan.py",
    "trunk/user/busybox/busybox-1.24.x/include/libbb.h",
    "trunk/user/busybox/busybox-1.24.x/include/procps_pidlist_policy.h",
    "trunk/user/busybox/busybox-1.24.x/init/bootchartd.c",
    "trunk/user/busybox/busybox-1.24.x/init/halt.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/find_pid_by_name.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_pidlist_policy.c",
    "trunk/user/busybox/busybox-1.24.x/procps/kill.c",
    "trunk/user/busybox/busybox-1.24.x/procps/pidof.c",
    "trunk/user/busybox/busybox-1.24.x/selinux/sestatus.c",
)
for path in required_paths:
    quoted = f'"{path}"'
    require(quoted in push_paths and quoted in pr_paths,
            f"push and pull_request filters must include {path}")
require("procps_pidlist_policy.c" in WORKFLOW and
        "check_busybox_pidlist_scan.py" in WORKFLOW,
        "workflow must execute the C regression and source contract")

print("BusyBox procps PID-list error propagation contract: PASS")
