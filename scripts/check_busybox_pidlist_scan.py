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
PGREP = (BB / "procps/pgrep.c").read_text()
LSOF = (BB / "procps/lsof.c").read_text()
PS = (BB / "procps/ps.c").read_text()
PSTREE = (BB / "procps/pstree.c").read_text()
TOP = (BB / "procps/top.c").read_text()
MDEV = (BB / "util-linux/mdev.c").read_text()
FUSER = (BB / "procps/fuser.c").read_text()
FUSER_POLICY = (BB / "include/fuser_scan_policy.h").read_text()
FUSER_TEST = (BB / "libbb/tests/fuser_scan_policy.c").read_text()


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



# Direct procps_scan clients must not report a partial process inventory as complete.
pgrep = body(PGREP, "int pgrep_main(")
pgrep_loop = pgrep.index("while ((proc = procps_scan(")
pgrep_guard = pgrep.index("if (errno != 0", pgrep_loop)
pgrep_cleanup = pgrep.index("if (cmd_last)", pgrep_guard)
require(pgrep_loop < pgrep_guard < pgrep_cleanup and
        "!(OPT_FIRST && matched_pid != 0)" in pgrep[pgrep_guard:pgrep_cleanup],
        "pgrep/pkill must surface incomplete scans but preserve intentional -o early-stop semantics")
require('bb_perror_msg("can\'t scan /proc")' in pgrep,
        "pgrep/pkill must report process-list read failures")

lsof = body(LSOF, "int lsof_main(")
lsof_loop = lsof.index("while ((proc = procps_scan(")
lsof_guard = lsof.index("if (errno != 0)", lsof_loop)
require(lsof_loop < lsof_guard and
        'bb_perror_msg("can\'t scan /proc")' in lsof and
        "return EXIT_FAILURE;" in lsof[lsof_guard:],
        "lsof must fail rather than print a success result for a partial inventory")

require(PS.count("if (errno != 0)") >= 2 and
        PS.count('bb_perror_msg("can\'t scan /proc")') >= 2 and
        PS.count("return EXIT_FAILURE;") >= 2,
        "both ps build variants must report procfs scan failures")

mread = body(PSTREE, "static int mread_proc(")
require("if (errno != 0)" in mread and "return -1;" in mread and
        "if (mread_proc() != 0)" in PSTREE,
        "pstree must discard a partial hierarchy and propagate scan failure")

top_main = body(TOP, "int top_main(")
top_loop = top_main.index("while ((p = procps_scan(")
top_error = top_main.index("if (errno != 0)", top_loop)
top_empty = top_main.index("if (ntop == 0)", top_error)
require(top_loop < top_error < top_empty and
        "scan_failed ? EXIT_FAILURE : EXIT_SUCCESS" in top_main,
        "top must not present a partial process snapshot as a successful refresh")

pgrep_main = body(PGREP, "int pgrep_main(")
pgrep_scan = pgrep_main.index("while ((proc = procps_scan(")
pkill_stage = pgrep_main.index("if (pkill && !OPT_FIRST)", pgrep_scan)
stage_write = pgrep_main.index("pending_pids[pending_count++] = proc->pid", pkill_stage)
first_action = pgrep_main.index("act(proc->pid, cmd, signo)", stage_write)
first_break = pgrep_main.index("if (OPT_FIRST)", first_action)
scan_error = pgrep_main.index("if (errno != 0 && !(OPT_FIRST", first_break)
scan_failure_return = pgrep_main.index("return EXIT_FAILURE;", scan_error)
discard_stage = pgrep_main.index("free(pending_pids)", scan_error)
commit_loop = pgrep_main.index("for (i = 0; i < pending_count; i++)", scan_failure_return)
commit_action = pgrep_main.index("act(pending_pids[i], NULL, signo)", commit_loop)
require(pgrep_scan < pkill_stage < stage_write < first_action < first_break <
        scan_error < discard_stage < scan_failure_return < commit_loop < commit_action,
        "pkill must stage ordinary matches, discard them on scan failure, and signal only after successful EOF")
require("if (pkill && !OPT_FIRST)" in pgrep_main and
        "pending_pids = xrealloc_vector(pending_pids, 2, pending_count);" in pgrep_main and
        "if (OPT_FIRST)\n\t\t\t\t\tbreak;" in pgrep_main,
        "normal pkill must grow a PID vector while preserving the intentional -o early-stop path")
require("if (ENABLE_FEATURE_CLEAN_UP)" in pgrep_main[discard_stage:scan_failure_return] and
        "free(pending_pids);" in pgrep_main[discard_stage:scan_failure_return],
        "failed scans must release staged PID storage when cleanup is enabled")
require("if (ENABLE_FEATURE_CLEAN_UP)\n\t\tfree(pending_pids);" in pgrep_main[commit_action:],
        "successful pkill scans must release staged PID storage when cleanup is enabled")

# errno is the EOF/error discriminator used by procps_scan consumers. Reset it
# immediately before each new scan so earlier syscalls cannot masquerade as
# enumeration failures.
require(pgrep.rfind("errno = 0;", 0, pgrep_loop) >= 0,
        "pgrep/pkill must reset errno before starting a process scan")
require(lsof.rfind("errno = 0;", 0, lsof_loop) >= 0,
        "lsof must reset errno before starting a process scan")
ps_loops = []
ps_cursor = 0
while True:
    position = PS.find("while ((p = procps_scan(", ps_cursor)
    if position < 0:
        break
    ps_loops.append(position)
    ps_cursor = position + 1
ps_first_reset = PS.rfind("errno = 0;", 0, ps_loops[0]) if ps_loops else -1
ps_second_reset = PS.rfind("errno = 0;", 0, ps_loops[1]) if len(ps_loops) > 1 else -1
require(len(ps_loops) == 2 and ps_first_reset >= 0 and
        ps_second_reset > ps_loops[0],
        "both ps implementations must reset errno before their process scans")
pstree_loop = PSTREE.index("while ((p = procps_scan(")
require(PSTREE.rfind("errno = 0;", 0, pstree_loop) >= 0,
        "pstree must reset errno before reading the process hierarchy")
require(top_main.rfind("errno = 0;", 0, top_loop) >= 0,
        "top must reset errno before each process snapshot")
mdev_loop = MDEV.index("while ((p = procps_scan(")
require(MDEV.rfind("errno = 0;", 0, mdev_loop) >= 0,
        "mdev must reset errno before scanning peer processes")

signal_mdevs = body(MDEV, "static int signal_mdevs(")
require("if (errno != 0)" in signal_mdevs and "return -1;" in signal_mdevs and
        "if (signal_mdevs(my_pid) != 0)" in MDEV and
        "process_scan_failed ? EXIT_FAILURE : EXIT_SUCCESS" in MDEV,
        "mdev must propagate an incomplete notification-process scan")

direct_scan_paths = (
    "trunk/user/busybox/busybox-1.24.x/procps/pgrep.c",
    "trunk/user/busybox/busybox-1.24.x/procps/lsof.c",
    "trunk/user/busybox/busybox-1.24.x/procps/ps.c",
    "trunk/user/busybox/busybox-1.24.x/procps/pstree.c",
    "trunk/user/busybox/busybox-1.24.x/procps/top.c",
    "trunk/user/busybox/busybox-1.24.x/util-linux/mdev.c",
)
for path in direct_scan_paths:
    quoted = f'"{path}"'
    require(quoted in push_paths and quoted in pr_paths,
            f"push and pull_request filters must include {path}")


# fuser must reject incomplete /proc traversals before any signal is sent.
fuser_scan = body(FUSER, "static enum fuser_scan_result scan_recursive(")
require("errno = 0;" in fuser_scan and "d_ent = readdir(d);" in fuser_scan and
        "FUSER_SCAN_ERROR" in fuser_scan,
        "fuser must detect and propagate incomplete directory enumeration")
require("errno != ENOENT && errno != ESRCH" in fuser_scan,
        "fuser must distinguish vanished procfs entries from permission/I/O failures")
fuser_pid_case = fuser_scan[fuser_scan.index("case PROC_DIR:"):
                            fuser_scan.index("case PROC_DIR_LINKS:")]
pre_identity = fuser_pid_case.index("read_pid_start_time(pid, &start_time)")
child_scan = fuser_pid_case.index("child_result = scan_recursive(subpath)")
post_identity = fuser_pid_case.index("read_pid_start_time(pid, &after_start_time)", child_scan)
generation_compare = fuser_pid_case.index("after_start_time != start_time", post_identity)
remember = fuser_pid_case.index("remember_pid(pid, start_time)", generation_compare)
require("if (option_mask32 & OPT_KILL)" in fuser_pid_case and
        pre_identity < child_scan < post_identity < generation_compare < remember and
        "if (remember_pid(pid, start_time) != 0)" in fuser_pid_case and
        "kill(" not in fuser_pid_case and "printf(" not in fuser_pid_case,
        "fuser -k must fence PID generation around each process subtree and fail on staging errors")
reader = body(FUSER, "static int read_pid_start_time(")
require("open_read_close" not in reader and "interruptions < 8U" in reader and
        "fuser_scan_parse_start_time(buffer, used, pid, start_time)" in reader,
        "fuser stat reads must be EINTR-bounded and must validate the requested PID")
remember = body(FUSER, "static int remember_pid(")
require("fuser_scan_next_capacity" in remember and
        "G.matched_pid_capacity = (unsigned int)new_capacity;" in remember and
        "new_capacity * sizeof(*G.matched_pids)" in remember,
        "fuser match staging must grow geometrically with allocation-overflow checks")
fuser_main = body(FUSER, "int fuser_main(")
validator = body(FUSER, "static int validate_staged_pid_generations(")
require("read_pid_start_time" in validator and
        "current_start_time != G.matched_pids[read_index].start_time" in validator and
        "G.matched_pid_count = write_index;" in validator and
        "else if (G.matched_pid_count == 0)" in fuser_main and
        "scan_result = FUSER_SCAN_EMPTY;" in fuser_main,
        "all staged generations must be checked, vanished entries compacted, and an empty survivor set reported as empty")
preflight = fuser_main.index("validate_staged_pid_generations()")
fuser_error = fuser_main.index("if (scan_result == FUSER_SCAN_ERROR)")
fuser_commit = fuser_main.index("if (fuser_scan_may_signal(scan_result))")
fuser_recheck = fuser_main.index("read_pid_start_time(", fuser_commit)
fuser_kill = fuser_main.index("kill(G.matched_pids[i].pid", fuser_recheck)
require(preflight < fuser_error < fuser_commit < fuser_recheck < fuser_kill and
        "if (identity_status == 0)" in fuser_main[fuser_recheck:fuser_kill] and
        "current_start_time != G.matched_pids[i].start_time" in fuser_main and
        'printf("%d ", (int)G.matched_pids[i].pid)' in fuser_main and
        "ssize_t length = read(" in reader and
        "process scan incomplete; no processes signalled" in fuser_main,
        "fuser must preflight every candidate, then revalidate each PID immediately before its signal")
for token in ("FUSER_SCAN_ERROR = -1", "FUSER_SCAN_EMPTY = 0",
              "FUSER_SCAN_MATCH = 1", "return FUSER_SCAN_ERROR;",
              "result == FUSER_SCAN_MATCH"):
    require(token in FUSER_POLICY, f"fuser policy must retain {token}")
require("test_errors_override_partial_matches" in FUSER_TEST and
        "test_signals_require_complete_positive_inventory" in FUSER_TEST and
        "test_start_time_parser_handles_parentheses_in_comm" in FUSER_TEST and
        "test_start_time_parser_rejects_wrong_pid_and_invalid_state" in FUSER_TEST and
        "test_start_time_parser_rejects_truncated_and_overflow" in FUSER_TEST and
        "test_only_disappearance_errors_are_ignored" in FUSER_TEST and
        "test_match_vector_growth_is_geometric_and_bounded" in FUSER_TEST and
        "fuser_scan_next_capacity" in FUSER_TEST and
        "fuser_scan_parse_start_time" in FUSER_TEST and
        "fuser_scan_result_merge(FUSER_SCAN_MATCH, FUSER_SCAN_ERROR)" in FUSER_TEST,
        "fuser host regression must cover PID identity, malformed stat records and disappearance classification")
require("parsed_pid != (unsigned long long)expected_pid" in FUSER_POLICY and
        'strchr("RSDZTtXxKWPI"' in FUSER_POLICY and
        "fuser_scan_error_is_gone" in FUSER_POLICY,
        "PID stat parser must verify path PID and a valid kernel task state")

print("BusyBox procps PID-list, direct scanner and fuser fail-closed contract: PASS")
