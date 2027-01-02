#!/usr/bin/env python3
"""Check BusyBox callers fail closed when procfs PID enumeration is incomplete."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
BUSYBOX_CONFIG = (ROOT / "trunk/configs/boards/busybox.config").read_text()
KILL = (BB / "procps/kill.c").read_text()
PIDOF = (BB / "procps/pidof.c").read_text()
PIDOF_TESTSUITE = (BB / "testsuite/pidof.tests").read_text()
PIDOF_SINGLE_POLICY = (BB / "include/pidof_single_policy.h").read_text()
PIDOF_SINGLE_TEST = (BB / "libbb/tests/pidof_single_policy.c").read_text()
BOOTCHARTD = (BB / "init/bootchartd.c").read_text()
HALT = (BB / "init/halt.c").read_text()
SESTATUS = (BB / "selinux/sestatus.c").read_text()
FIND_PID = (BB / "libbb/find_pid_by_name.c").read_text()
API = (BB / "include/libbb.h").read_text()
POLICY = (BB / "include/procps_pidlist_policy.h").read_text()
TEST = (BB / "libbb/tests/procps_pidlist_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/busybox-procps-stat-regression.yml").read_text()
DBDC_WORKFLOW = (ROOT / ".github/workflows/wireless-dbdc-build.yml").read_text()
PGREP = (BB / "procps/pgrep.c").read_text()
PGREP_POLICY = (BB / "include/pgrep_pid_policy.h").read_text()
PGREP_POLICY_TEST = (BB / "libbb/tests/pgrep_pid_policy.c").read_text()
PROCPS = (BB / "libbb/procps.c").read_text()
PROCPS_IO_POLICY = (BB / "libbb/procps_io_policy.h").read_text()
PROCPS_SCAN_ALLOC_POLICY = (BB / "include/procps_scan_alloc_policy.h").read_text()
PROCPS_SCAN_ALLOC_TEST = (BB / "libbb/tests/procps_scan_alloc_policy.c").read_text()
PROCPS_ARGV_RESET_POLICY = (BB / "include/procps_argv_reset_policy.h").read_text()
PROCPS_ARGV_RESET_TEST = (BB / "libbb/tests/procps_argv_reset_policy.c").read_text()
PROCPS_IO_TEST = (BB / "libbb/tests/procps_io_policy.c").read_text()
LSOF = (BB / "procps/lsof.c").read_text()
LSOF_FD_POLICY = (BB / "include/lsof_fd_path_policy.h").read_text()
LSOF_FD_TEST = (BB / "libbb/tests/lsof_fd_path_policy.c").read_text()
PS = (BB / "procps/ps.c").read_text()
PSTREE = (BB / "procps/pstree.c").read_text()
TOP = (BB / "procps/top.c").read_text()
MDEV = (BB / "util-linux/mdev.c").read_text()
TIMEOUT = (BB / "miscutils/timeout.c").read_text()
TIMEOUT_POLICY = (BB / "include/timeout_parent_policy.h").read_text()
FUSER = (BB / "procps/fuser.c").read_text()
FUSER_POLICY = (BB / "include/fuser_scan_policy.h").read_text()
FUSER_TEST = (BB / "libbb/tests/fuser_scan_policy.c").read_text()
STAT_POLICY = (BB / "libbb/procps_stat_policy.h").read_text()
STAT_TEST = (BB / "libbb/tests/procps_stat_policy.c").read_text()
NAME_POLICY = (BB / "include/procps_name_policy.h").read_text()
NAME_TEST = (BB / "libbb/tests/procps_name_policy.c").read_text()
IFPLUGD = (BB / "networking/ifplugd.c").read_text()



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


KILL5_POLICY = (BB / "include/killall5_scan_policy.h").read_text()
KILL5_TEST = (BB / "libbb/tests/killall5_scan_policy.c").read_text()

alloc_scan = body(PROCPS, "static procps_status_t* FAST_FUNC alloc_procps_scan(")
scan_entry = body(PROCPS, "procps_status_t* FAST_FUNC procps_scan(")
require('#include "procps_scan_alloc_policy.h"' in PROCPS and
        "procps_scan_allocate_with(sizeof(*sp), calloc, opendir, free" in alloc_scan and
        "&scan_state, &proc_dir" in alloc_scan and
        "sp = scan_state;" in alloc_scan and
        "(void **)&sp" not in alloc_scan and
        "sp->dir = proc_dir;" in alloc_scan and
        "xzalloc(" not in alloc_scan and "xopendir(" not in alloc_scan and
        "if (!sp)" in scan_entry and "return NULL;" in scan_entry and
        "procps_scan_allocate_with" in PROCPS_SCAN_ALLOC_POLICY and
        "test_calloc_failure_returns_enomem_before_open" in PROCPS_SCAN_ALLOC_TEST and
        "test_opendir_failure_releases_state_and_preserves_error" in PROCPS_SCAN_ALLOC_TEST and
        "test_success_preserves_errno_and_returns_open_directory" in PROCPS_SCAN_ALLOC_TEST,
        "procps scan initialization must return allocation/open failures instead of exiting while callers have peers stopped")

scan_loop_start = scan_entry.index("for (;;) {")
scan_argv_reset = scan_entry.index(
    "procps_scan_reset_argv(&sp->argv0, &sp->argv_len);", scan_loop_start
)
scan_exe_reset = scan_entry.index("free(sp->exe);", scan_argv_reset)
scan_context_reset = scan_entry.index("free(sp->context);", scan_exe_reset)
scan_first_task_readdir = scan_entry.index(
    "procps_readdir_with_retry(sp->task_dir)", scan_loop_start
)
scan_first_proc_readdir = scan_entry.index(
    "procps_readdir_with_retry(sp->dir)", scan_loop_start
)
scan_pid_parse = scan_entry.index(
    "pid = bb_strtou(entry->d_name, NULL, 10);", scan_first_proc_readdir
)
scan_context_read = scan_entry.index("getpidcon(sp->pid, &sp->context)")
scan_exe_read = scan_entry.index("sp->exe = xmalloc_readlink(filename)")
scan_argv_read = scan_entry.index("read_to_alloc_buf(filename, &cmdline")
scan_argv_block = scan_entry[
    scan_entry.index("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))"):
    scan_entry.index("#endif", scan_entry.index("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))"))
]
require('#include "procps_argv_reset_policy.h"' in PROCPS and
        "procps_scan_reset_argv" in PROCPS_ARGV_RESET_POLICY and
        "test_reset_releases_previous_argv_and_length" in PROCPS_ARGV_RESET_TEST and
        "test_reset_is_safe_for_empty_and_repeated_state" in PROCPS_ARGV_RESET_TEST and
        scan_loop_start < scan_argv_reset < scan_exe_reset < scan_context_reset <
        scan_first_task_readdir < scan_first_proc_readdir < scan_pid_parse and
        scan_context_reset < scan_context_read and
        scan_exe_reset < scan_exe_read and
        scan_argv_reset < scan_argv_read and
        "free(sp->argv0);" not in scan_argv_block and
        "sp->argv0 = NULL;" not in scan_argv_block and
        "sp->argv_len = 0;" not in scan_argv_block and
        scan_entry.count("procps_scan_reset_argv(") == 1,
        "procps_scan must clear argv, executable and context identity before a per-PID early exit can leak old metadata")

KILL5_TEST = (BB / "libbb/tests/killall5_scan_policy.c").read_text()
START_STOP_DAEMON = (BB / "debianutils/start_stop_daemon.c").read_text()
SSDD_POLICY = (BB / "include/start_stop_daemon_readdir_policy.h").read_text()
SSDD_TEST = (BB / "libbb/tests/start_stop_daemon_readdir_policy.c").read_text()
SSDD_PID_POLICY = (BB / "include/start_stop_daemon_pid_policy.h").read_text()
SSDD_PID_TEST = (BB / "libbb/tests/start_stop_daemon_pid_policy.c").read_text()
SSDD_EXEC_POLICY = (BB / "include/start_stop_daemon_exec_policy.h").read_text()
SSDD_EXEC_TEST = (BB / "libbb/tests/start_stop_daemon_exec_path_policy.c").read_text()
SSDD_NAME_POLICY = (BB / "include/start_stop_daemon_name_policy.h").read_text()
SSDD_NAME_TEST = (BB / "libbb/tests/start_stop_daemon_name_policy.c").read_text()
SSDD_USER_POLICY = (BB / "include/start_stop_daemon_user_policy.h").read_text()
SSDD_USER_TEST = (BB / "libbb/tests/start_stop_daemon_user_policy.c").read_text()
SSDD_STOP_POLICY = (BB / "include/start_stop_daemon_stop_policy.h").read_text()
SSDD_STOP_TEST = (BB / "libbb/tests/start_stop_daemon_stop_policy.c").read_text()

find_pid = body(FIND_PID, "pid_t* FAST_FUNC find_pid_by_name(")
name_matcher = body(FIND_PID, "int FAST_FUNC procps_status_matches_name(")
find_scan_errno_reset = find_pid.index("errno = 0;")
find_scan = find_pid.index("while ((p = procps_scan(")
find_non_init_scan = find_pid.index(
    "if (procps_pidlist_inventory_counts_pid(p->pid, getpid()))", find_scan
)
find_non_init_mark = find_pid.index("non_init_pid_seen = 1;", find_non_init_scan)
find_pending_grow = find_pid.index("grown_pending = procps_pidlist_vector_grow_with(")
find_pending_failure = find_pid.index("if (!grown_pending)", find_pending_grow)
find_pending_cleanup = find_pid.index("free_procps_scan(p)", find_pending_failure)
find_stage_pid = find_pid.index("pending[pending_count].pid = p->pid", find_pending_failure)
find_stage_generation = find_pid.index("pending[pending_count].start_time = p->start_time", find_stage_pid)
find_scan_complete = find_pid.index(
    "if (!procps_pidlist_inventory_is_complete(errno, non_init_pid_seen))",
    find_stage_generation
)
find_scan_error = find_pid.index("int scan_error = errno ? errno : EIO;", find_scan_complete)
find_scan_cleanup = find_pid.index("free(pending);", find_scan_error)
find_scan_return = find_pid.index("return NULL;", find_scan_cleanup)
find_pidlist_alloc = find_pid.index("pidList = calloc(1, sizeof(*pidList));", find_scan_return)
find_pidlist_initial_failure = find_pid.index("if (!pidList)", find_pidlist_alloc)
find_revalidate = find_pid.index("procps_pid_name_matches(", find_pidlist_initial_failure)
find_revalidate_error = find_pid.index("if (status < 0)", find_revalidate)
find_pidlist_grow = find_pid.index("grown_pid_list = procps_pidlist_vector_grow_with(", find_revalidate_error)
find_pidlist_failure = find_pid.index("if (!grown_pid_list)", find_pidlist_grow)
find_append = find_pid.index("pidList[matched_count++] = pending[i].pid", find_pidlist_failure)
pending_failure_body = find_pid[find_pending_failure:find_stage_pid]
initial_failure_body = find_pid[find_pidlist_initial_failure:find_revalidate]
pidlist_failure_body = find_pid[find_pidlist_failure:find_append]
require(find_scan_errno_reset < find_scan < find_non_init_scan < find_non_init_mark <
        find_pending_grow < find_pending_failure < find_pending_cleanup < find_stage_pid <
        find_stage_generation < find_scan_complete < find_scan_error <
        find_scan_cleanup < find_scan_return < find_pidlist_alloc <
        find_pidlist_initial_failure < find_revalidate < find_revalidate_error <
        find_pidlist_grow < find_pidlist_failure < find_append and
        "PSSCAN_START_TIME" in find_pid and
        "procps_pidlist_inventory_is_complete(errno, non_init_pid_seen)" in find_pid and
        "procps_pidlist_inventory_counts_pid(p->pid, getpid())" in find_pid and
        "non_init_pid_seen = 1;" in find_pid and
        "procps_status_matches_name(p, procName)" in find_pid and
        "free(pending);" in pending_failure_body and
        "free_procps_scan(p);" in pending_failure_body and
        "errno = alloc_error;" in pending_failure_body and
        "free(pending);" in initial_failure_body and
        "errno = scan_error;" in find_pid[find_scan_error:find_scan_return] and
        "free(pending);" in find_pid[find_scan_cleanup:find_scan_return] and
        "free(pidList);" in pidlist_failure_body and
        "free(pending);" in pidlist_failure_body and
        "errno = alloc_error;" in pidlist_failure_body,
        "find_pid_by_name must fail closed and release its scan and both staged arrays on allocation failure")
require("procps_pidlist_inventory_counts_pid(pid_t candidate_pid, pid_t current_pid)" in POLICY and
        "return candidate_pid > 1 && candidate_pid != current_pid;" in POLICY and
        "procps_pidlist_inventory_is_complete(int scan_error, int non_init_pid_seen)" in POLICY and
        "return scan_error == 0 && non_init_pid_seen != 0;" in POLICY and
        "test_inventory_ignores_pid1_and_the_current_process" in TEST and
        "procps_pidlist_inventory_counts_pid(42, 42)" in TEST and
        "test_empty_procfs_inventory_is_not_an_empty_match_result" in TEST and
        "procps_pidlist_inventory_is_complete(0, 0)" in TEST and
        "procps_pidlist_vector_grow_with" in POLICY and
        "new_count > max_size / item_size" in POLICY and
        "errno = ENOMEM" in POLICY and
        "test_pidlist_vector_growth_and_zero_fill" in TEST and
        "test_pidlist_vector_growth_failure_preserves_old_buffer" in TEST and
        "test_pidlist_vector_growth_failure_without_errno_uses_enomem" in TEST and
        "test_pidlist_vector_growth_rejects_overflow" in TEST and
        "test_pidlist_vector_growth_rejects_invalid_arguments" in TEST,
        "PID-list vector growth must be overflow-checked and fault-tested for allocation failures")
require("procps_pidlist_vector_grow_with" in FIND_PID and
        '#include "procps_pidlist_policy.h"' in FIND_PID and
        "return realloc(items, bytes);" in FIND_PID and
        "pidList = calloc(1, sizeof(*pidList));" in FIND_PID and
        "pidList = xzalloc(" not in FIND_PID and
        "return xrealloc(items, bytes);" not in FIND_PID,
        "find_pid_by_name must use recoverable, nonfatal allocation paths")
comm_matcher = body(FIND_PID, "static int comm_match(")
require("procps_name_comm_argv_matches(" in comm_matcher and
        "p->comm, p->argv0, p->argv_len, procName" in comm_matcher and
        "return comm_match(p, procName);" in name_matcher and
        "p->argv0" not in name_matcher,
        "the shared process-name matcher must correlate bounded argv with /proc stat comm")
require("# CONFIG_FEATURE_PREFER_APPLETS is not set" in BUSYBOX_CONFIG and
        "# CONFIG_FEATURE_SH_STANDALONE is not set" in BUSYBOX_CONFIG,
        "comm-correlated process matching requires BusyBox applet preference and standalone shell modes to remain disabled")

name_reader = body(FIND_PID, "static int procps_name_read_file(")
name_stat = body(FIND_PID, "static int procps_name_read_stat(")
name_recheck = body(FIND_PID, "int FAST_FUNC procps_pid_name_matches(")
require("procps_open_with_retry" in name_reader and
        "procps_read_with_retry" in name_reader and
        "overflow_probe" in name_reader and
        "procps_scan_error_is_gone" in name_reader and
        "close_status" in name_reader,
        "killall name revalidation must use bounded, complete, close-aware procfs reads")
require("procps_stat_comm_bounds" in name_stat and
        "procps_stat_pid_start_time" in name_stat and
        "comm_length >= comm_capacity" in name_stat,
        "killall name revalidation must bind comm and start_time to the requested PID")
require(name_recheck.count('procps_name_read_stat(pid,') == 3 and
        name_recheck.count('procps_name_read_file(pid, "cmdline"') == 2 and
        "start_before == expected_start_time" in name_recheck and
        "start_middle == expected_start_time" in name_recheck and
        "start_after == expected_start_time" in name_recheck and
        "strcmp(comm_before, comm_middle)" in name_recheck and
        "strcmp(comm_middle, comm_after)" in name_recheck and
        "cmdline_before_length == cmdline_after_length" in name_recheck and
        "memcmp(cmdline_before, cmdline_after" in name_recheck and
        "procps_status_matches_name(&current, proc_name)" in name_recheck,
        "killall must re-read stat/cmdline around execve and reapply the original name predicate")
require("procps_pid_name_matches(unsigned int pid" in API and
        "procps_name_match_decide" in NAME_POLICY and
        "test_exec_or_generation_changes_are_skipped" in NAME_TEST and
        "test_incomplete_reads_fail_closed" in NAME_TEST,
        "killall current-name policy must expose a tri-state API and regress PID reuse/exec changes")
require("Returns NULL when procfs enumeration fails" in API,
        "the API declaration must document the nullable result")

kill_main = body(KILL, "int kill_main(")
killall5_parser = body(KILL, "static int parse_killall5_omit_args(")
require("bb_strtoi(arg, &end, 10)" in killall5_parser and
        "end != arg && *end == '\\0'" in killall5_parser and
        "killall5_omit_pid_is_valid(" in killall5_parser and
        "omit, parse_error," in killall5_parser and
        "xrealloc_vector(list, 2, *omit_count)" in killall5_parser and
        "return -1;" in killall5_parser and
        "parsed > 0" in KILL5_POLICY and
        "test_omit_pid_requires_a_complete_positive_number" in KILL5_TEST,
        "killall5 must reject partial, non-positive or overflowing -o PID arguments before process side effects")
killall5 = body(kill_main, "if (killall5)")
parse_pos = killall5.index("parse_killall5_omit_args(argv")
stop_pos = killall5.index("kill(-1, SIGSTOP)")
while_pos = killall5.index("while ((p = procps_scan(")
stage_grow = killall5.index("grown_pending = procps_pidlist_vector_grow_with(", while_pos)
stage_failure = killall5.index("if (!grown_pending)", stage_grow)
stage_error = killall5.index("killall5_stage_allocation_error(errno)", stage_failure)
stage_scan_cleanup = killall5.index("free_procps_scan(p)", stage_error)
stage_scan_reset = killall5.index("p = NULL;", stage_scan_cleanup)
stage_errno_restore = killall5.index("errno = allocation_error;", stage_scan_reset)
stage_resume = killall5.index("goto resume;", stage_errno_restore)
stage_pid = killall5.index("pending[pending_count].pid = (pid_t)p->pid", stage_resume)
stage_time = killall5.index("pending[pending_count].start_time = p->start_time", stage_pid)
non_init_scan = killall5.index(
    "if (procps_pidlist_inventory_counts_pid((pid_t)p->pid, getpid()))",
    while_pos
)
non_init_mark = killall5.index("non_init_pid_seen = 1;", non_init_scan)
scan_error_pos = killall5.index("if (errno != 0)", stage_time)
inventory_gate = killall5.index(
    "killall5_inventory_is_complete(scan_error, non_init_pid_seen)",
    scan_error_pos
)
empty_inventory_error = killall5.index("if (scan_error == 0)", inventory_gate)
preflight_loop = killall5.index("for (i = 0; i < pending_count; i++)", inventory_gate)
preflight_identity = killall5.index("procps_pid_generation_is_current(", preflight_loop)
preflight_decision = killall5.index("killall5_generation_decision(identity_status, errno)", preflight_identity)
preflight_skip = killall5.index("pending[i].pid = 0;", preflight_decision)
preflight_abort = killall5.index("if (signal_error != 0)", preflight_skip)
preflight_resume = killall5.index("goto resume;", preflight_abort)
signal_loop = killall5.index("for (i = 0; i < pending_count; i++)", preflight_resume)
signal_identity = killall5.index("procps_pid_generation_is_current(", signal_loop)
generation_gate = killall5.index("killall5_generation_decision(identity_status, errno)", signal_identity)
target_signal = killall5.index("kill(pending[i].pid, signo)", generation_gate)
resume_pos = killall5.index("resume:", target_signal)
continue_pos = killall5.index("kill(-1, SIGCONT)", resume_pos)
scan_report = killall5.index('bb_perror_msg("process scan failed")', continue_pos)
allocation_report = killall5.index(
    'bb_perror_msg("cannot stage process list")', scan_report
)
allocation_errno = killall5.rfind("errno = allocation_error;", 0, allocation_report)
signal_report = killall5.index("bb_perror_msg(\"can't signal pid %d\"", allocation_report)
assert "signal pid %d" in killall5[signal_report:signal_report + 100]
resume_report = killall5.index('bb_perror_msg("can\'t resume processes")', signal_report)
combined_error_gate = killall5.index(
    "if (scan_error != 0 || allocation_error != 0 ||",
    resume_report
)
preflight_body = killall5[preflight_loop:preflight_abort]
scan_body = killall5[while_pos:scan_error_pos]
require(parse_pos < stop_pos < while_pos < stage_grow < stage_failure <
        stage_error < stage_scan_cleanup < stage_scan_reset <
        stage_errno_restore < stage_resume < stage_pid < stage_time < scan_error_pos <
        inventory_gate < preflight_loop < preflight_identity <
        preflight_decision < preflight_skip < preflight_abort < preflight_resume <
        signal_loop < signal_identity < generation_gate < target_signal <
        resume_pos < continue_pos < scan_report < allocation_report <
        signal_report < resume_report < combined_error_gate and
        "kill(pending[i].pid, signo)" not in preflight_body and
        "return 1;" in killall5[combined_error_gate:],
        "killall5 must preflight all identities before signalling and report resume failure even when another phase also failed")
require(non_init_scan < non_init_mark < scan_error_pos < inventory_gate < empty_inventory_error < preflight_loop and
        "scan_error = EIO;" in killall5[empty_inventory_error:preflight_loop] and
        "PSSCAN_PID|PSSCAN_SID|PSSCAN_START_TIME" in killall5 and
        "procps_pidlist_inventory_counts_pid((pid_t)p->pid, getpid())" in scan_body and
        "non_init_pid_seen = 1;" in scan_body and
        scan_body.index("non_init_pid_seen = 1;") < scan_body.index("p->pid == 1") and
        "killall5_pid_is_omitted((pid_t)p->pid, omit_pids, omit_count)" in scan_body and
        "kill(p->pid, signo)" not in scan_body,
        "killall5 must not signal a process during procfs enumeration")
stage_failure_body = killall5[stage_failure:stage_resume + len("goto resume;")]
require("struct killall5_candidate *pending = NULL;" in killall5 and
        "pending = xzalloc(" not in killall5 and
        "pending = xrealloc_vector(" not in scan_body and
        "return realloc(items, bytes);" in KILL and
        allocation_errno >= 0 and allocation_errno < allocation_report and
        "free(pending);" in killall5 and "free(omit_pids);" in killall5 and
        "allocation_error" in killall5 and "signal_error" in killall5 and
        "resume_error" in killall5 and
        "free_procps_scan(p);" in stage_failure_body and
        "p = NULL;" in stage_failure_body and
        "errno = allocation_error;" in stage_failure_body and
        "goto resume;" in stage_failure_body and
        "killall5_stage_allocation_error" in KILL5_POLICY and
        "test_staging_allocation_error_is_preserved" in KILL5_TEST and
        "return 1;" in killall5[combined_error_gate:],
        "killall5 must restore the stopped cohort and release staged state after recoverable allocation failure")
require("killall5_inventory_is_complete(int scan_error, int non_init_pid_seen)" in KILL5_POLICY and
        "return scan_error == 0 && non_init_pid_seen != 0;" in KILL5_POLICY and
        "KILLALL5_GENERATION_SIGNAL" in KILL5_POLICY and
        "KILLALL5_GENERATION_SKIP" in KILL5_POLICY and
        "KILLALL5_GENERATION_ERROR" in KILL5_POLICY,
        "killall5 production policy must distinguish complete scans and generation outcomes")
for token in ("test_incomplete_inventory_never_authorizes_signals",
              "test_empty_or_pid1_only_inventory_is_incomplete",
              "test_staging_allocation_error_is_preserved",
              "test_vanished_generation_is_skipped",
              "test_reused_pid_generation_is_skipped",
              "test_unexpected_identity_errors_abort_signal_pass",
              "test_late_preflight_error_prevents_signal_commit",
              "BusyBox killall5 complete-snapshot policy regression: PASS"):
    require(token in KILL5_TEST, f"killall5 C regression must retain {token}")

killall = body(KILL, "static int killall_by_name(")
scan_pos = killall.index("while ((proc = procps_scan(")
inventory_probe = killall.index(
    "if (procps_pidlist_inventory_counts_pid((pid_t)proc->pid, self))",
    scan_pos
)
inventory_mark = killall.index("non_init_pid_seen = 1;", inventory_probe)
name_pos = killall.index("procps_status_matches_name(proc, proc_name)", inventory_mark)
stage_pid = killall.index("pending[pending_count].pid = (pid_t)proc->pid", name_pos)
stage_time = killall.index("pending[pending_count].start_time = proc->start_time", stage_pid)
complete_scan = killall.index("if (errno != 0)", stage_time)
inventory_gate = killall.index(
    "if (!procps_killall_inventory_is_complete(",
    complete_scan
)
preflight = killall.index("/* Preflight every candidate", inventory_gate)
preflight_generation = killall.index("procps_pid_name_matches(", preflight)
signal_recheck = killall.index("procps_pid_name_matches(", preflight_generation + 1)
first_signal = killall.index("kill(pending[i].pid, signo)", signal_recheck)
require("PSSCAN_START_TIME" in killall and
        "test_killall_rejects_an_empty_procfs_inventory" in TEST and
        scan_pos < inventory_probe < inventory_mark < name_pos < stage_pid < stage_time <
        complete_scan < inventory_gate < preflight < preflight_generation < signal_recheck < first_signal,
        "killall must fully scan, pin, revalidate the current name and generation, then signal only a current match")

name_preflight = killall.index("procps_pid_name_matches(", preflight)
name_signal_recheck = killall.index("procps_pid_name_matches(", name_preflight + 1)
name_signal = killall.index("kill(pending[i].pid, signo)", name_signal_recheck)
require(name_preflight < name_signal_recheck < name_signal and
        killall.count("procps_pid_name_matches(") == 2 and
        "procps_pid_generation_is_current(" not in killall,
        "killall must revalidate the current process name both before the signal phase and immediately before kill(2)")
killall_compact = "".join(killall.split())
killall_inventory_policy = body(POLICY, "procps_killall_inventory_is_complete(")
require("procps_killall_inventory_is_complete(scan_error,non_init_pid_seen)" in killall_compact and
        "matched_self" not in killall_inventory_policy and
        "procps_killall_inventory_is_complete(int scan_error, int non_init_pid_seen)" in POLICY and
        "errno = EIO;" in POLICY and
        "procps_killall_name_result(signaled, error_count, matched_self)" in killall and
        killall.count("procps_killall_name_result(0, 0, matched_self)") == 2 and
        "procps_killall_name_result" in POLICY and
        "test_killall_self_match_does_not_prove_inventory_complete" in TEST and
        "test_killall_self_match_survives_candidate_exit_races" in TEST,
        "killall must require an independent procfs witness while preserving self-match result semantics")

dbdc_push, dbdc_rest = DBDC_WORKFLOW.split("  pull_request:", 1)
dbdc_pr, _dbdc_suffix = dbdc_rest.split("  workflow_dispatch:", 1)
for path in (
    "trunk/user/busybox/busybox-1.24.x/procps/kill.c",
    "trunk/user/busybox/busybox-1.24.x/include/procps_pidlist_policy.h",
):
    marker = f'      - "{path}"'
    require(dbdc_push.count(marker) == 1 and dbdc_pr.count(marker) == 1,
            f"DBDC must trigger once for {path} on push and pull_request")

pidof = body(PIDOF, "int pidof_main(")
pidof_scan = pidof.index("find_pid_by_name(*argv)")
pidof_guard = pidof.index("PROCPS_PIDLIST_SCAN_ERROR", pidof_scan)
pidof_reverse = pidof.index("pidlist_reverse(pidList)", pidof_guard)
require(pidof_scan < pidof_guard < pidof_reverse,
        "pidof must guard the nullable list before reversing or iterating")
require("scan_failed ? EXIT_FAILURE : first" in pidof,
        "pidof must report incomplete enumeration as failure")

pidof_cleanup = pidof.index("free(pidList);", pidof_reverse)
pidof_single_policy = pidof.index("pidof_single_should_stop_after_match(", pidof_cleanup)
pidof_outer_stop = pidof.index("break;", pidof_single_policy)
pidof_next_name = pidof.index("argv++", pidof_outer_stop)
require(pidof_cleanup < pidof_single_policy < pidof_outer_stop < pidof_next_name and
        "ENABLE_FEATURE_PIDOF_SINGLE && (opt & OPT_SINGLE)" in
        pidof[pidof_single_policy:pidof_next_name] and
        "!first" in pidof[pidof_single_policy:pidof_next_name],
        "pidof -s must stop the outer NAME loop only after emitting its first non-omitted PID")
require("pidof_single_should_stop_after_match" in PIDOF_SINGLE_POLICY and
        "pidof_single_should_stop_after_match(1, 1) == 1" in PIDOF_SINGLE_TEST and
        "pidof_single_should_stop_after_match(1, 0) == 0" in PIDOF_SINGLE_TEST and
        'pidof -s pidof.tests pidof.tests' in PIDOF_TESTSUITE,
        "pidof -s regression must cover found and no-result names plus multiple NAME arguments")
require('"trunk/user/busybox/busybox-1.24.x/include/pidof_single_policy.h"' in WORKFLOW and
        '"trunk/user/busybox/busybox-1.24.x/libbb/tests/pidof_single_policy.c"' in WORKFLOW,
        "procps workflow must run when the pidof policy or regression test changes")

boot_stop = body(BOOTCHARTD, "static int bootchartd_stop_processes(")
boot_scan = boot_stop.index("while ((proc = procps_scan(")
boot_non_init_scan = boot_stop.index(
    "if (procps_pidlist_inventory_counts_pid((pid_t)proc->pid, self_pid))",
    boot_scan
)
boot_non_init_mark = boot_stop.index("non_init_pid_seen = 1;", boot_non_init_scan)
boot_match = boot_stop.index('procps_status_matches_name(proc, "bootchartd")', boot_non_init_mark)
boot_stage_pid = boot_stop.index("pending[pending_count].pid = (pid_t)proc->pid", boot_match)
boot_stage_time = boot_stop.index("pending[pending_count].start_time = proc->start_time", boot_stage_pid)
boot_scan_complete = boot_stop.index("if (errno != 0)", boot_stage_time)
boot_inventory_gate = boot_stop.index(
    "if (!procps_pidlist_inventory_is_complete(0, non_init_pid_seen))",
    boot_scan_complete
)
boot_preflight = boot_stop.index("/* Preflight all PID generations", boot_inventory_gate)
boot_preflight_identity = boot_stop.index("procps_pid_name_matches(", boot_preflight)
boot_signal_phase = boot_stop.index("/* Revalidate each candidate immediately before SIGUSR1. */", boot_preflight_identity)
boot_signal_identity = boot_stop.index("procps_pid_name_matches(", boot_signal_phase)
boot_signal = boot_stop.index("kill(pending[i].pid, SIGUSR1)", boot_signal_identity)
require("PSSCAN_PID|PSSCAN_COMM|PSSCAN_ARGVN|PSSCAN_START_TIME" in boot_stop and
        "errno = 0;" in boot_stop and
        'pending[i].start_time, "bootchartd"' in boot_stop and
        boot_stop.count("procps_pid_name_matches(") == 2 and
        "procps_pid_generation_is_current(" not in boot_stop and
        boot_scan < boot_non_init_scan < boot_non_init_mark < boot_match <
        boot_stage_pid < boot_stage_time < boot_scan_complete <
        boot_inventory_gate < boot_preflight < boot_preflight_identity < boot_signal_phase <
        boot_signal_identity < boot_signal,
        "bootchartd stop must complete and preflight its PID/start_time snapshot, then revalidate each generation before SIGUSR1")
boot_grow = boot_stop.index("grown_pending = procps_pidlist_vector_grow_with(", boot_scan)
boot_alloc_failure = boot_stop.index("if (!grown_pending)", boot_grow)
boot_alloc_error = boot_stop.index("int saved_error = errno > 0 ? errno : ENOMEM;", boot_alloc_failure)
boot_scan_cleanup = boot_stop.index("free_procps_scan(proc);", boot_alloc_error)
boot_iter_reset = boot_stop.index("proc = NULL;", boot_scan_cleanup)
boot_pending_cleanup = boot_stop.index("free(pending);", boot_iter_reset)
boot_alloc_report = boot_stop.index('bb_perror_msg("cannot stage bootchartd process list")', boot_pending_cleanup)
boot_alloc_return = boot_stop.index("return EXIT_FAILURE;", boot_alloc_report)
require(boot_scan < boot_grow < boot_alloc_failure < boot_alloc_error <
        boot_scan_cleanup < boot_iter_reset < boot_pending_cleanup <
        boot_alloc_report < boot_alloc_return and
        "struct bootchartd_pid_candidate *pending = NULL;" in boot_stop and
        "pending = xzalloc(" not in boot_stop and
        "pending = xrealloc_vector(" not in boot_stop and
        "return realloc(items, bytes);" in BOOTCHARTD and
        "procps_pidlist_vector_grow_with" in BOOTCHARTD,
        "bootchartd must stop before signaling when recoverable PID snapshot growth fails")
require("procps_pidlist_inventory_counts_pid((pid_t)proc->pid, self_pid)" in boot_stop and
        "errno = EIO;" in boot_stop[boot_inventory_gate:boot_preflight] and
        "free(pending);" in boot_stop[boot_inventory_gate:boot_preflight] and
        "PROCPS_PID_GENERATION_SKIP" in boot_stop and
        "PROCPS_PID_GENERATION_ERROR" in boot_stop and
        "errno != ESRCH" in boot_stop and
        'bb_perror_msg_and_die("can\'t scan bootchartd processes")' in boot_stop,
        "bootchartd stop must skip vanished/reused tasks and fail closed on unreadable identity or incomplete scans")

boot_main = body(BOOTCHARTD, "int bootchartd_main(")
boot_stop_call = boot_main.index("return bootchartd_stop_processes(parent_pid)")
require('find_pid_by_name("bootchartd")' not in boot_main and
        boot_stop_call > boot_main.index("if (cmd == CMD_STOP)"),
        "bootchartd stop must use the generation-aware helper instead of a PID-only list")

halt_find = body(HALT, "static int find_first_pid_generation_by_name(")
halt_scan = halt_find.index("procps_scan(proc,")
halt_non_init_scan = halt_find.index(
    "if (procps_pidlist_inventory_counts_pid((pid_t)proc->pid, getpid()))",
    halt_scan
)
halt_non_init_mark = halt_find.index("non_init_pid_seen = 1;", halt_non_init_scan)
halt_name = halt_find.index("procps_status_matches_name(proc, name)", halt_non_init_mark)
halt_stage_pid = halt_find.index("*pid = (pid_t)proc->pid", halt_name)
halt_stage_time = halt_find.index("*start_time = proc->start_time", halt_stage_pid)
halt_complete = halt_find.index("if (errno != 0)", halt_stage_time)
halt_inventory_gate = halt_find.index(
    "if (!found &&", halt_complete
)
halt_inventory_helper = halt_find.index(
    "procps_pidlist_inventory_is_complete(0, non_init_pid_seen)", halt_inventory_gate
)
halt_return_found = halt_find.index("return found;", halt_inventory_helper)
require("procps_pidlist_policy.h" in HALT and
        "procps_pidlist_inventory_counts_pid((pid_t)proc->pid, getpid())" in halt_find and
        "errno = EIO;" in halt_find[halt_inventory_gate:halt_return_found] and
        "PSSCAN_PID|PSSCAN_COMM|PSSCAN_ARGVN|PSSCAN_START_TIME" in halt_find and
        "errno = 0;" in halt_find and
        halt_scan < halt_non_init_scan < halt_non_init_mark < halt_name <
        halt_stage_pid < halt_stage_time < halt_complete < halt_inventory_gate <
        halt_inventory_helper < halt_return_found,
        "halt must collect the first linuxrc PID/start_time from a complete procfs scan")

halt_main = body(HALT, "int halt_main(")
halt_select = halt_main.index('find_first_pid_generation_by_name(\n\t\t\t\t"linuxrc"')
halt_recheck = halt_main.index("procps_pid_name_matches(", halt_select)
halt_decide = halt_main.index("procps_pid_generation_decide(status, errno)", halt_recheck)
halt_signal = halt_main.index("kill(linuxrc_pid, signals[which])", halt_decide)
require(halt_select < halt_recheck < halt_decide < halt_signal and
        'linuxrc_start_time, "linuxrc"' in halt_main and
        "procps_pid_generation_is_current(" not in halt_main and
        "decision == PROCPS_PID_GENERATION_SIGNAL" in halt_main and
        "find_pid_by_name(\"linuxrc\")" not in HALT and
        'bb_perror_msg_and_die("can\'t scan for linuxrc")' in HALT,
        "halt must revalidate the captured linuxrc generation immediately before signalling and fail on incomplete scans")

require("test_pid_generation_decisions" in TEST and
        "procps_pid_generation_decide(-1, EAGAIN)" in TEST and
        "procps_pid_generation_decide(-1, EACCES)" in TEST,
        "halt generation decisions must remain covered by the shared PID policy regression")


timeout_main = body(TIMEOUT, "int timeout_main(")
timeout_capture = timeout_main.index("parent = getpid();")
timeout_read = timeout_main.index("procps_read_pid_start_time(", timeout_capture)
timeout_fork = timeout_main.index("pid = xvfork();", timeout_read)
timeout_daemonize = timeout_main.index("bb_daemonize_or_rexec(0,", timeout_fork)
timeout_poll = timeout_main.index("procps_pid_generation_is_current(", timeout_daemonize)
timeout_final_check = timeout_main.index("procps_pid_generation_is_current(", timeout_poll + 1)
timeout_signal = timeout_main.index("kill(parent, signo)", timeout_final_check)
require('#include "procps_pidlist_policy.h"' in TIMEOUT and
        "parent = getpid();" in timeout_main and
        timeout_capture < timeout_read < timeout_fork < timeout_daemonize <
        timeout_poll < timeout_final_check < timeout_signal and
        "parent = getppid();" not in timeout_main and
        timeout_main.count("procps_pid_generation_is_current(") == 2,
        "timeout must pin its own PID generation before fork, preserve it across daemonization, poll and recheck immediately before signaling")
require("timeout_parent_start_time_parse(parent_start_arg," in timeout_main and
        "if (!parent && parent_start_arg)" in timeout_main and
        'xasprintf("-p%u"' in timeout_main and
        'xasprintf("-P%llu"' in timeout_main and
        "reexec_argv[optind + 2] = NULL;" in timeout_main and
        "text[0] < '0' || text[0] > '9'" in TIMEOUT_POLICY and
        "strtoull(text, &end, 10)" in TIMEOUT_POLICY and
        'xasprintf("-P%llu"' in TIMEOUT,
        "timeout NOMMU re-exec must carry and strictly parse the original wrapper generation")
require("test_timeout_parent_reuse_before_signal_is_skipped" in TEST and
        "test_timeout_parent_start_time_parse" in TEST and
        "timeout_parent_start_time_parse(overflow_text, &start_time)" in TEST and
        "ULLONG_MAX" in TEST and
        "4294967297ULL" in (BB / "libbb/tests/procps_stat_policy.c").read_text() and
        "4294967296ULL" in PGREP_POLICY_TEST and
        "4294967295ULL" in PGREP_POLICY_TEST,
        "timeout regression must cover late PID reuse and strict start_time argument parsing")


se_verbose = body(SESTATUS, "static int display_verbose(void)")
se_scan = se_verbose.index("find_pid_by_name(bb_basename(pc[i]))")
se_guard = se_verbose.index("if (!pidList)", se_scan)
se_mark_error = se_verbose.index("scan_failed = 1;", se_guard)
se_use = se_verbose.index("if (pidList[0] > 0", se_mark_error)
se_result = se_verbose.index("return scan_failed;", se_use)
require(se_scan < se_guard < se_mark_error < se_use < se_result and
        'bb_perror_msg("can\'t scan process list for %s", pc[i])' in se_verbose,
        "sestatus must report incomplete process scans and preserve a failure result while continuing other entries")
se_main = body(SESTATUS, "int sestatus_main(")
se_verbose_call = se_main.index("display_verbose()")
se_failure = se_main.index("return 1;", se_verbose_call)
se_success = se_main.index("return 0;", se_failure)
require(se_verbose_call < se_failure < se_success,
        "sestatus -v must return failure after any incomplete process scan")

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
require("test_pid_generation_decisions" in TEST and
        "procps_pid_generation_decide(-1, EAGAIN)" in TEST and
        "procps_pid_generation_decide(-1, EACCES)" in TEST and
        "PROCPS_PID_GENERATION_SIGNAL" in POLICY and
        "PROCPS_PID_GENERATION_SKIP" in POLICY and
        "PROCPS_PID_GENERATION_ERROR" in POLICY,
        "host regression must distinguish current, vanished/reused and unreadable PID identities")

push_paths = WORKFLOW.split("  push:", 1)[1].split("  pull_request:", 1)[0]
pr_paths = WORKFLOW.split("  pull_request:", 1)[1].split("  workflow_dispatch:", 1)[0]
required_paths = (
    ".github/workflows/busybox-procps-stat-regression.yml",
    "scripts/check_busybox_pidlist_scan.py",
    "trunk/user/busybox/busybox-1.24.x/include/libbb.h",
    "trunk/user/busybox/busybox-1.24.x/include/procps_pidlist_policy.h",
    "trunk/user/busybox/busybox-1.24.x/init/bootchartd.c",
    "trunk/user/busybox/busybox-1.24.x/init/halt.c",
    "trunk/user/busybox/busybox-1.24.x/miscutils/timeout.c",
    "trunk/user/busybox/busybox-1.24.x/include/timeout_parent_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/find_pid_by_name.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/procps_pidlist_policy.c",
    "trunk/user/busybox/busybox-1.24.x/procps/kill.c",
    "trunk/user/busybox/busybox-1.24.x/procps/pidof.c",
    "trunk/user/busybox/busybox-1.24.x/include/pidof_single_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/pidof_single_policy.c",
    "trunk/user/busybox/busybox-1.24.x/testsuite/pidof.tests",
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
require('#include "procps_pidlist_policy.h"' in PGREP and
        "procps_pidlist_vector_grow_with(" in PGREP and
        "procps_pidlist_vector_grow_with" in POLICY,
        "pgrep must include the PID-list allocation policy used for recoverable candidate-vector growth")
pgrep_loop = pgrep.index("while ((proc = procps_scan(")
pgrep_non_init_scan = pgrep.index(
    "if (procps_pidlist_inventory_counts_pid(proc->pid, pid))", pgrep_loop
)
pgrep_non_init_mark = pgrep.index("non_init_pid_seen = 1;", pgrep_non_init_scan)
pgrep_self_skip = pgrep.index("if (proc->pid == pid)", pgrep_non_init_mark)
pgrep_scan_snapshot = pgrep.index("scan_error = errno;", pgrep_self_skip)
pgrep_inventory_gate = pgrep.index("if (scan_error == 0 &&", pgrep_scan_snapshot)
pgrep_inventory_helper = pgrep.index(
    "procps_pidlist_inventory_is_complete(scan_error, non_init_pid_seen)",
    pgrep_inventory_gate
)
pgrep_preflight = pgrep.index("if (pkill && pending_count != 0", pgrep_inventory_helper)
pgrep_guard = pgrep.index("pgrep_pid_scan_error_blocks_signal(", pgrep_preflight)
pgrep_cleanup = pgrep.index("if (selected_cmd)", pgrep_guard)
require(pgrep_loop < pgrep_non_init_scan < pgrep_non_init_mark < pgrep_self_skip <
        pgrep_scan_snapshot < pgrep_inventory_gate < pgrep_inventory_helper <
        pgrep_preflight < pgrep_guard < pgrep_cleanup and
        "scan_error = EIO;" in pgrep[pgrep_inventory_gate:pgrep_preflight] and
        "pgrep_pid_scan_error_blocks_signal(scan_error)" in
        pgrep[pgrep_guard:pgrep_cleanup] and
        "pgrep_pid_scan_error_blocks_signal(scan_error," not in
        pgrep[pgrep_guard:pgrep_cleanup] and
        "if (identity_error && errno != 0)" in pgrep[pgrep_guard:pgrep_cleanup] and
        "if (scan_error == 0)" in pgrep[pgrep_guard:pgrep_cleanup] and
        "if (selected_cmd)" in pgrep[pgrep_guard:] and
        "selected_cmd = saved_cmd;" in pgrep and
        "selected_start_time = proc->start_time;" in pgrep and
        "selected_pid = proc->pid;" in pgrep and
        "return pkill ? pgrep_pid_signal_exit_status((unsigned int)signaled_count) : matched_pid == 0;" in pgrep,
        "pgrep/pkill must preserve scan errors and report success only when pkill signals at least one process")
require("test_scan_error_signal_gate" in PGREP_POLICY_TEST and
        "pgrep_pid_scan_error_blocks_signal(EIO) == 1" in PGREP_POLICY_TEST and
        "pgrep_pid_scan_error_blocks_signal(EIO, 1, 1)" not in PGREP_POLICY_TEST,
        "pgrep scan-error gate must block every oldest/newest decision based on an incomplete inventory")
require('bb_perror_msg("can\'t scan /proc")' in pgrep,
        "pgrep/pkill must report process-list read failures")

lsof = body(LSOF, "int lsof_main(")
lsof_loop = lsof.index("while ((proc = procps_scan(")
lsof_non_init_scan = lsof.index(
    "if (procps_pidlist_inventory_counts_pid(proc->pid, getpid()))",
    lsof_loop
)
lsof_non_init_mark = lsof.index("non_init_pid_seen = 1;", lsof_non_init_scan)
lsof_self_skip = lsof.index("if (getpid() == proc->pid)", lsof_non_init_mark)
lsof_scan_error = lsof.index("if (scan_error != 0)", lsof_self_skip)
lsof_errno_guard = lsof.index("if (errno != 0)", lsof_scan_error)
lsof_inventory_gate = lsof.index(
    "if (!procps_pidlist_inventory_is_complete(0, non_init_pid_seen))",
    lsof_errno_guard
)
require(lsof_loop < lsof_non_init_scan < lsof_non_init_mark < lsof_self_skip <
        lsof_scan_error < lsof_errno_guard < lsof_inventory_gate and
        '#include "procps_pidlist_policy.h"' in LSOF and
        "errno = EIO;" in lsof[lsof_inventory_gate:] and
        'bb_perror_msg("can\'t scan /proc")' in lsof and
        "return EXIT_FAILURE;" in lsof[lsof_inventory_gate:],
        "lsof must reject empty/PID-1-only procfs inventories and fail on partial scans")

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

pgrep_reader = body(PROCPS, "int FAST_FUNC procps_read_pid_start_time(")
require("procps_open_with_retry" in pgrep_reader and
        "procps_read_with_retry" in pgrep_reader and
        "close_status" in pgrep_reader and
        "procps_stat_pid_start_time" in pgrep_reader and
        pgrep_reader.count("errno = 0;") >= 3,
        "shared PID generation reads must use bounded procfs I/O, clear errno on valid/disappeared races, and parse PID-bound stat records")
pgrep_generation = body(PROCPS, "int FAST_FUNC procps_pid_generation_is_current(")
require("int status = procps_read_pid_start_time(pid, &current_start_time);" in pgrep_generation and
        "current_start_time != expected_start_time" in pgrep_generation and
        "errno = EAGAIN;" in pgrep_generation and
        "pgrep_stat_identity_parse" in PGREP and
        "procps_stat_pid_start_time" in PGREP_POLICY and
        "start_before != expected_start_time" in PGREP and
        "start_after == expected_start_time" in PGREP and
        "cmdline_before_length == cmdline_after_length" in PGREP,
        "pgrep must bind each candidate to the original PID generation and stable current stat/cmdline snapshot")
require("procps_stat_pid_start_time" in STAT_POLICY and
        "test_pid_start_time_parser_binds_pid_and_generation" in STAT_TEST and
        "start_time values above ULLONG_MAX are rejected" in STAT_TEST,
        "stat identity regression must cover PID binding, comm parentheses and overflow")

pgrep_candidate = body(PGREP, "static int pgrep_candidate_matches_current(")
stat_before = pgrep_candidate.index('pgrep_read_procfs_file(pid, "stat"')
cmdline_before = pgrep_candidate.index('pgrep_read_procfs_file(pid, "cmdline"')
stat_middle = pgrep_candidate.index('pgrep_read_procfs_file(pid, "stat"', stat_before + 1)
cmdline_after = pgrep_candidate.index('pgrep_read_procfs_file(pid, "cmdline"', cmdline_before + 1)
stat_after = pgrep_candidate.index('pgrep_read_procfs_file(pid, "stat"', stat_middle + 1)
require(stat_before < cmdline_before < stat_middle < cmdline_after < stat_after and
        pgrep_candidate.count('pgrep_read_procfs_file(pid, "stat"') == 3 and
        pgrep_candidate.count('pgrep_read_procfs_file(pid, "cmdline"') == 2 and
        pgrep_candidate.count("pgrep_stat_identity_parse(") == 3 and
        "start_before != expected_start_time" in pgrep_candidate and
        "start_middle == expected_start_time" in pgrep_candidate and
        "start_after == expected_start_time" in pgrep_candidate and
        "cmdline_before_length == cmdline_after_length" in pgrep_candidate and
        "memcmp(cmdline_before, cmdline_after, cmdline_before_length)" in pgrep_candidate,
        "pkill must snapshot current stat/cmdline repeatedly and reject exec/argument or PID-generation changes")
require("ppid2match" in pgrep_candidate and "sid2match" in pgrep_candidate and
        "regexec(regex, command, 1, match, 0)" in pgrep_candidate and
        "pattern_matches ^ invert" in pgrep_candidate and
        "match[0].rm_so == 0" in pgrep_candidate,
        "pkill must reapply PPID, SID, regex, inversion and whole-command filters against current procfs data")
require("pgrep_stat_identity_parse" in PGREP_POLICY and
        "procps_stat_comm_bounds" in PGREP_POLICY and
        "procps_stat_pid_start_time" in PGREP_POLICY and
        "pgrep_pid_candidate_result" in PGREP_POLICY and
        "pgrep_pid_start_time_preferred" in PGREP_POLICY and
        "candidate_start_time < selected_start_time" in PGREP_POLICY and
        "candidate_start_time > selected_start_time" in PGREP_POLICY,
        "the pgrep policy must parse PID-bound stat identity and classify incomplete or mismatched snapshots")

pgrep_reader = body(PGREP, "static int pgrep_read_procfs_file(")
pgrep_retry_reader = body(PGREP, "static ssize_t pgrep_procfs_read_with_retry(")
require("pgrep_pid_read_bounded_record_with(" in pgrep_reader and
        "pgrep_procfs_read_with_retry, NULL" in pgrep_reader and
        "procps_read_with_retry(fd, buffer, length)" in pgrep_retry_reader and
        "close_status" in pgrep_reader and
        "EOVERFLOW" in PGREP_POLICY and
        "read_callback(fd, &overflow, 1U, context)" in PGREP_POLICY,
        "pkill current-command revalidation must read complete bounded procfs records and reject truncation")
for token in ("test_bounded_procfs_record_read", "script.chunk = 3U",
              "assert(errno == EOVERFLOW);", "assert(errno == EACCES);",
              "assert(length == 77U);", "assert(length == 55U);"):
    require(token in PGREP_POLICY_TEST,
            f"pkill bounded procfs reader regression must retain {token}")
for token in ("test_stat_identity_parser", "test_candidate_result",
              "assert(errno == EACCES);", "assert(errno == EIO);",
              "assert(errno == EINVAL);",
              "BusyBox pgrep oldest/newest selection, pkill current-command and PID-generation policy regression: PASS"):
    require(token in PGREP_POLICY_TEST,
            f"pkill current-command regression must retain {token}")

for token in ("test_start_time_selection_uses_process_age",
               "pgrep_pid_start_time_preferred(90UL, 100UL, 1, 1) == 1",
               "pgrep_pid_start_time_preferred(110UL, 100UL, 1, 0) == 1",
               "pgrep_pid_scan_error_blocks_signal(EIO) == 1"):
    require(token in PGREP_POLICY_TEST,
            f"pgrep oldest/newest selection regression must retain {token}")

pgrep_act = body(PGREP, "static int act(unsigned pid, char *cmd, int signo)")
require("int kill_status = kill(pid, signo);" in pgrep_act and
        "pgrep_pid_signal_result(kill_status, kill_error)" in pgrep_act,
        "pkill must report whether kill(2) actually delivered the requested signal")
require("pgrep_pid_signal_exit_status" in PGREP_POLICY and
        "successful_signals != 0U ? 0 : 1" in PGREP_POLICY,
        "pkill must fail when matching PIDs could not be signalled")
for token in ("pgrep_pid_signal_result(-1, EPERM) == 0",
              "pgrep_pid_signal_result(0, EPERM) == 1",
              "pgrep_pid_signal_exit_status(0U) == 1",
              "pgrep_pid_signal_exit_status(1U) == 0"):
    require(token in PGREP_POLICY_TEST, f"pkill signal-result regression must retain {token}")
pgrep_main = body(PGREP, "int pgrep_main(")
pgrep_scan = pgrep_main.index("while ((proc = procps_scan(")
pgrep_select = pgrep_main.index("if (OPT_FIRST || OPT_LAST)", pgrep_scan)
pgrep_preference = pgrep_main.index("pgrep_pid_start_time_preferred(", pgrep_select)
pgrep_selected_strdup = pgrep_main.index("char *saved_cmd = strdup(cmd);", pgrep_preference)
pgrep_selected_failure = pgrep_main.index("if (!saved_cmd)", pgrep_selected_strdup)
pgrep_selected_cleanup = pgrep_main.index("free_procps_scan(proc);", pgrep_selected_failure)
pgrep_selected_reset = pgrep_main.index("proc = NULL;", pgrep_selected_cleanup)
pgrep_selected_errno = pgrep_main.index("errno = allocation_error;", pgrep_selected_reset)
pgrep_selected_break = pgrep_main.index("break;", pgrep_selected_errno)
pgrep_stage_grow = pgrep_main.index(
    "grown_pending = procps_pidlist_vector_grow_with(", pgrep_selected_break
)
pgrep_stage_failure = pgrep_main.index("if (!grown_pending)", pgrep_stage_grow)
pgrep_stage_cleanup = pgrep_main.index("free_procps_scan(proc);", pgrep_stage_failure)
pgrep_stage_reset = pgrep_main.index("proc = NULL;", pgrep_stage_cleanup)
pgrep_stage_errno = pgrep_main.index("errno = allocation_error;", pgrep_stage_reset)
pgrep_stage_break = pgrep_main.index("break;", pgrep_stage_errno)
pgrep_stage = pgrep_main.index(
    "pending_pids[pending_count].pid = proc->pid", pgrep_stage_break
)
pgrep_stage_time = pgrep_main.index(
    "pending_pids[pending_count].start_time = proc->start_time", pgrep_stage
)
pgrep_preflight = pgrep_main.index("if (pkill && pending_count != 0", pgrep_stage_time)
pgrep_error = pgrep_main.index(
    "if (identity_error || allocation_error != 0 ||", pgrep_preflight
)
pgrep_allocation_report = pgrep_main.index(
    'bb_perror_msg("cannot stage process list")', pgrep_error
)
pgrep_commit = pgrep_main.index("for (i = 0; i < pending_count; i++)", pgrep_error)
pgrep_recheck = pgrep_main.index("pgrep_candidate_matches_current(", pgrep_commit)
pgrep_kill = pgrep_main.index("act(pending_pids[i].pid, NULL, signo)", pgrep_recheck)
require("PSSCAN_START_TIME" in pgrep_main and
        "if (pkill || OPT_FIRST || OPT_LAST)" in pgrep_main and
        "return realloc(items, bytes);" in PGREP and
        "pending_pids = xrealloc_vector(" not in pgrep_main and
        "selected_cmd = saved_cmd;" in pgrep_main and
        "selected_start_time = proc->start_time;" in pgrep_main and
        "selected_pid = proc->pid;" in pgrep_main and
        pgrep_scan < pgrep_select < pgrep_preference < pgrep_selected_strdup <
        pgrep_selected_failure < pgrep_selected_cleanup < pgrep_selected_reset <
        pgrep_selected_errno < pgrep_selected_break < pgrep_stage_grow <
        pgrep_stage_failure < pgrep_stage_cleanup < pgrep_stage_reset <
        pgrep_stage_errno < pgrep_stage_break < pgrep_stage < pgrep_stage_time <
        pgrep_preflight < pgrep_error < pgrep_allocation_report and
        pgrep_commit < pgrep_recheck < pgrep_kill and
        "pending_pids[kept++] = pending_pids[i];" in pgrep_main and
        "pgrep_pid_start_time_preferred" in PGREP_POLICY and
        "pgrep_pid_scan_error_blocks_signal(scan_error)" in pgrep_main and
        "pgrep_pid_scan_error_blocks_signal(scan_error," not in pgrep_main,
        "pgrep/pkill -o and -n must select by process start_time after a complete inventory; pkill then revalidates PID generations before signalling")

selection_branch = pgrep_main[pgrep_select:pgrep_stage_grow]
selection_first_break = selection_branch.index("break;")
selection_last_break = selection_branch.rindex("break;")
selection_continue = selection_branch.index("continue;", selection_last_break)
require(selection_branch.count("break;") == 2 and
        "if (preferred < 0)" in selection_branch and
        selection_branch.index("identity_error = 1;") < selection_first_break <
        selection_branch.index("if (!saved_cmd)") and
        selection_branch.index("allocation_error = errno > 0 ? errno : ENOMEM;") <
        selection_last_break < selection_continue,
        "oldest/newest selection may stop scanning only after identity or allocation failure, never after the first candidate")

selected_preflight = pgrep_main.index(
    "if (pkill && selected_cmd && selected_pid != 0"
)
selected_action = pgrep_main.index("if (selected_cmd)", selected_preflight)
selected_recheck = pgrep_main.index("pgrep_candidate_matches_current(", selected_action)
selected_signal = pgrep_main.index("act(selected_pid, selected_cmd, signo)", selected_recheck)
selected_error = pgrep_main.index("return EXIT_FAILURE;", selected_recheck)
require(selected_preflight < selected_action < selected_recheck < selected_signal < selected_error and
        "selected_start_time = proc->start_time;" in pgrep_main and
        "if (status > 0)" in pgrep_main[selected_recheck:selected_signal] and
        "if (status < 0)" in pgrep_main[selected_recheck:selected_error],
        "pkill -o/-n must revalidate the selected PID generation and current command immediately before signal")

require("free_procps_scan(proc);" in pgrep_main and
        "free_procps_scan(proc);" in pgrep_main[pgrep_selected_failure:pgrep_stage_grow] and
        "free_procps_scan(proc);" in pgrep_main[pgrep_stage_failure:pgrep_stage] and
        "allocation_error = errno > 0 ? errno : ENOMEM;" in pgrep_main and
        "if (allocation_error != 0)" in pgrep_main[pgrep_error:pgrep_allocation_report + 120] and
        "if (identity_error || allocation_error != 0 ||" in pgrep_main and
        "pgrep_pid_scan_error_blocks_signal(scan_error)" in pgrep_main,
        "manual error exits must close the procfs iterator and incomplete scans must block oldest/newest decisions")

for path in ("trunk/user/busybox/busybox-1.24.x/include/pgrep_pid_policy.h",
             "trunk/user/busybox/busybox-1.24.x/libbb/tests/pgrep_pid_policy.c"):
    require(f'"{path}"' in WORKFLOW, f"BusyBox workflow must run when {path} changes")
require("Compile pgrep PID identity and current-match policy regression" in WORKFLOW and
        "busybox-pgrep-pid-policy" in WORKFLOW,
        "BusyBox workflow must compile and execute the new pkill identity regression")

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
mdev_scan = signal_mdevs.index("while ((p = procps_scan(")
mdev_non_init_scan = signal_mdevs.index(
    "if (procps_pidlist_inventory_counts_pid((pid_t)p->pid, (pid_t)my_pid))",
    mdev_scan
)
mdev_non_init_mark = signal_mdevs.index("non_init_pid_seen = 1;", mdev_non_init_scan)
mdev_grow = signal_mdevs.index("grown_pending = procps_pidlist_vector_grow_with(", mdev_non_init_mark)
mdev_alloc_failure = signal_mdevs.index("if (!grown_pending)", mdev_grow)
mdev_alloc_error = signal_mdevs.index("int saved_error = errno > 0 ? errno : ENOMEM;", mdev_alloc_failure)
mdev_scan_cleanup = signal_mdevs.index("free_procps_scan(p);", mdev_alloc_error)
mdev_iter_reset = signal_mdevs.index("p = NULL;", mdev_scan_cleanup)
mdev_stage = signal_mdevs.index("pending[pending_count].pid = p->pid", mdev_iter_reset)
mdev_stage_time = signal_mdevs.index("pending[pending_count].start_time = p->start_time", mdev_stage)
mdev_scan_error = signal_mdevs.index("if (errno != 0)", mdev_stage_time)
mdev_inventory_gate = signal_mdevs.index(
    "if (!procps_pidlist_inventory_is_complete(0, non_init_pid_seen))",
    mdev_scan_error
)
mdev_preflight = signal_mdevs.index("/*\n\t * Preflight every staged peer", mdev_inventory_gate)
mdev_preflight_loop = signal_mdevs.index("for (i = 0; i < pending_count; i++)", mdev_preflight)
mdev_preflight_identity = signal_mdevs.index("procps_pid_argv0_matches(", mdev_preflight_loop)
mdev_abort = signal_mdevs.index("if (signal_error != 0)", mdev_preflight_identity)
mdev_signal_loop = signal_mdevs.index("/* Revalidate the exact argv[0] predicate immediately before each signal. */", mdev_abort)
mdev_signal_identity = signal_mdevs.index("procps_pid_argv0_matches(", mdev_signal_loop)
mdev_kill = signal_mdevs.index("kill(pending[i].pid, SIGCHLD)", mdev_signal_identity)
argv0_recheck = body(FIND_PID, "int FAST_FUNC procps_pid_argv0_matches(")
require("procps_pidlist_policy.h" in MDEV and
        "procps_pidlist_inventory_counts_pid((pid_t)p->pid, (pid_t)my_pid)" in signal_mdevs and
        "errno = EIO;" in signal_mdevs[mdev_inventory_gate:mdev_preflight] and
        "free(pending);" in signal_mdevs[mdev_inventory_gate:mdev_preflight] and
        "PSSCAN_ARGV0|PSSCAN_START_TIME" in signal_mdevs and
        mdev_scan < mdev_non_init_scan < mdev_non_init_mark < mdev_grow <
        mdev_alloc_failure < mdev_alloc_error < mdev_scan_cleanup < mdev_iter_reset <
        mdev_stage < mdev_stage_time < mdev_scan_error < mdev_inventory_gate <
        mdev_preflight < mdev_preflight_loop < mdev_preflight_identity < mdev_abort <
        mdev_signal_loop < mdev_signal_identity < mdev_kill and
        'pending[i].start_time, "mdev"' in signal_mdevs and
        "procps_pid_generation_is_current(" not in signal_mdevs and
        "kill_error != ESRCH" in signal_mdevs and
        "free(pending);" in signal_mdevs and
        "struct mdev_pid_candidate *pending = NULL;" in signal_mdevs and
        "pending = xzalloc(" not in signal_mdevs and
        "pending = xrealloc_vector(" not in signal_mdevs and
        "return realloc(items, bytes);" in MDEV and
        "procps_pidlist_vector_grow_with" in MDEV and
        argv0_recheck.count('procps_name_read_stat(pid,') == 3 and
        argv0_recheck.count('procps_name_read_file(pid, "cmdline"') == 2 and
        "start_before == expected_start_time" in argv0_recheck and
        "start_middle == expected_start_time" in argv0_recheck and
        "start_after == expected_start_time" in argv0_recheck and
        "cmdline_before_length == cmdline_after_length" in argv0_recheck and
        "bb_basename(current.argv0)" in argv0_recheck and
        "!= '\\\\0'" not in argv0_recheck and
        "test_argv0_execve_changes_are_skipped" in NAME_TEST and
        "if (signal_mdevs(my_pid) != 0)" in MDEV and
        "process_scan_failed ? EXIT_FAILURE : EXIT_SUCCESS" in MDEV,
        "mdev must pin each original argv[0] identity and revalidate it after complete enumeration before SIGCHLD")

direct_scan_paths = (
    "trunk/user/busybox/busybox-1.24.x/libbb/procps.c",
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
parse_pid = fuser_pid_case.index("pid = (pid_t)bb_strtou(d_ent->d_name, NULL, 10)")
non_init_pid = fuser_pid_case.index(
    "if (procps_pidlist_inventory_counts_pid(pid, G.mypid))", parse_pid
)
non_init_mark = fuser_pid_case.index("G.non_init_pid_seen = 1;", non_init_pid)
self_skip = fuser_pid_case.index("if (pid == G.mypid)", non_init_mark)
pre_identity = fuser_pid_case.index("read_pid_start_time(pid, &start_time)")
child_scan = fuser_pid_case.index("child_result = scan_recursive(subpath)")
post_identity = fuser_pid_case.index("read_pid_start_time(pid, &after_start_time)", child_scan)
generation_compare = fuser_pid_case.index("after_start_time != start_time", post_identity)
remember = fuser_pid_case.index("remember_pid(pid, start_time)", generation_compare)
require("if (option_mask32 & OPT_KILL)" in fuser_pid_case and
        parse_pid < non_init_pid < non_init_mark < self_skip < pre_identity <
        child_scan < post_identity < generation_compare < remember and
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
fuser_scan_tree = body(FUSER, "static enum fuser_scan_result scan_recursive(")
readdir_check = fuser_scan_tree.index("d_ent = readdir(d)")
close_check = fuser_scan_tree.index("if (closedir(d) != 0)")
depth_restore = fuser_scan_tree.index("G.recursion_depth--;")
require(readdir_check < close_check < depth_restore and
        "scan_error = fuser_scan_preserve_error(scan_error, errno);" in fuser_scan_tree and
        "errno = scan_error ? scan_error : EIO;" in fuser_scan_tree,
        "fuser directory scans must fail closed on readdir/closedir errors and preserve the first errno")
fuser_net_parser = body(FUSER_POLICY, "fuser_scan_parse_network_target(")
fuser_protocol_name = body(FUSER_POLICY, "fuser_scan_network_protocol_name(")
fuser_network_parse = fuser_main.index("fuser_scan_parse_network_target(*pp, &port, &protocol)")
fuser_network_name = fuser_main.index("fuser_scan_network_protocol_name(protocol)", fuser_network_parse)
fuser_network_path = fuser_main.index('snprintf(path, sizeof(path), "/proc/net/%s", protocol_name)', fuser_network_name)
fuser_network_access = fuser_main.index("access(path, R_OK)", fuser_network_path)
fuser_network_scan = fuser_main.index("scan_proc_net_or_maps(path, port)", fuser_network_access)
fuser_file_fallback = fuser_main.index("xstat(*pp, &statbuf)", fuser_network_scan)
require(fuser_network_parse < fuser_network_name < fuser_network_path <
        fuser_network_access < fuser_network_scan < fuser_file_fallback and
        'sscanf(*pp, "%u/%4s"' not in fuser_main and
        "%4s" not in fuser_main,
        "fuser network arguments must be fully parsed before selecting an exact proc-net protocol path")
require("value > (65535U - digit) / 10U" in fuser_net_parser and
        'strcmp(p, "TCP6") == 0' in fuser_net_parser and
        'strcmp(p, "UDP6") == 0' in fuser_net_parser and
        "return NULL;" in fuser_protocol_name,
        "fuser network parser must bound decimal ports and accept only exact supported protocol names")
for token in ("test_network_target_parser_accepts_exact_protocols",
              "test_network_target_parser_rejects_partial_or_invalid_tokens",
              '"123/TCP6junk"', '"123/UDP-extra"', '"65536/TCP"',
              "assert(port == 77 && protocol == FUSER_NETWORK_UDP)"):
    require(token in FUSER_TEST, f"fuser network-target regression must retain {token}")

net_scan = body(FUSER, "scan_proc_net_or_maps(const char *path, unsigned port)")
require("ferror(f)" in net_scan and "fclose(f) != 0" in net_scan and
        "fuser_scan_preserve_error(saved_error, errno)" in net_scan and
        "errno = saved_error;" in net_scan,
        "fuser proc-net/maps streams must propagate read/close failures without hiding the primary errno")
require("fuser_scan_preserve_error" in FUSER_POLICY and
        "test_scan_cleanup_preserves_first_error" in FUSER_TEST and
        "assert(fuser_scan_preserve_error(EIO, EACCES) == EIO)" in FUSER_TEST,
        "fuser scan cleanup policy must have regression coverage for first-error precedence")

socket_call = net_scan.index("fd = socket(AF_INET, SOCK_DGRAM, 0);")
socket_check = net_scan.index("if (fd < 0)", socket_call)
stat_call = net_scan.index("stat_status = fstat(fd, &statbuf);", socket_check)
stat_capture = net_scan.index("stat_error = errno;", stat_call)
close_call = net_scan.index("close_status = close(fd);", stat_capture)
close_capture = net_scan.index("close_error = errno;", close_call)
socket_reset = net_scan.rfind("errno = 0;", 0, socket_call)
stat_reset = net_scan.rfind("errno = 0;", socket_check, stat_call)
close_reset = net_scan.rfind("errno = 0;", stat_capture, close_call)
socket_policy = net_scan.index("fuser_scan_socket_setup_error(", close_capture)
socket_failure = net_scan.index("if (saved_error != 0)", socket_policy)
stream_close = net_scan.index("if (fclose(f) != 0)", socket_failure)
socket_error_return = net_scan.index("return FUSER_SCAN_ERROR;", stream_close)
require(socket_call < socket_check < stat_call < stat_capture < close_call <
        close_capture < socket_policy < socket_failure < stream_close <
        socket_error_return and
        "socket_error = errno;" in net_scan and
        "errno = saved_error;" in net_scan[socket_failure:socket_error_return] and
        socket_reset >= 0 and socket_reset < socket_call and
        socket_call - socket_reset < 80 and
        socket_check < stat_reset and stat_reset < stat_call and
        stat_capture < close_reset and close_reset < close_call and
        "fuser_scan_socket_setup_error" in FUSER_POLICY and
        "test_proc_net_socket_identity_failures_are_errors" in FUSER_TEST,
        "fuser must fail closed and close the proc-net stream when socket/fstat/close cannot establish the inode device")
require("socket_fd < 0" in FUSER_POLICY and
        "stat_status != 0" in FUSER_POLICY and
        "close_status != 0" in FUSER_POLICY and
        "return socket_error != 0 ? socket_error : EIO;" in FUSER_POLICY and
        "return stat_error != 0 ? stat_error : EIO;" in FUSER_POLICY and
        "return close_error != 0 ? close_error : EIO;" in FUSER_POLICY,
        "fuser socket identity policy must preserve the first operation error and normalize missing errno to EIO")

fuser_scan_pid = body(FUSER, "static enum fuser_scan_result scan_pid_target_references(")
require('G.recursion_depth = PROC_DIR;' in fuser_scan_pid and
        'result = scan_recursive(path);' in fuser_scan_pid and
        'G.recursion_depth = saved_depth;' in fuser_scan_pid,
        "fuser per-PID rescan must enter and restore the correct procfs recursion depth")
fuser_identity = body(FUSER, "static int fuser_pid_still_matches_target(")
identity_before = fuser_identity.index("read_pid_start_time(pid, &current_start_time)")
target_walk = fuser_identity.index("scan_pid_target_references(pid)", identity_before)
identity_after = fuser_identity.index("read_pid_start_time(pid, &current_start_time)", target_walk)
require(identity_before < target_walk < identity_after and
        fuser_identity.count("current_start_time != expected_start_time") == 2 and
        "FUSER_SCAN_EMPTY" in fuser_identity and
        "return 1;" in fuser_identity,
        "fuser must verify the process generation around a fresh target-inode rescan")
target_validator = body(FUSER, "static int validate_staged_pid_matches(")
require("fuser_pid_still_matches_target(" in target_validator and
        "G.matched_pids[write_index++]" in target_validator and
        "G.matched_pid_count = write_index;" in target_validator,
        "fuser must preflight and compact only processes still referencing the target")
root_scan = fuser_main.index('scan_result = scan_recursive("/proc");')
scan_failed_override = fuser_main.index("if (G.scan_failed)", root_scan)
inventory_gate = fuser_main.index(
    "fuser_scan_require_non_init_inventory(", scan_failed_override
)
preflight = fuser_main.index("validate_staged_pid_generations()", inventory_gate)
target_preflight = fuser_main.index("validate_staged_pid_matches()", preflight)
fuser_error = fuser_main.index("if (scan_result == FUSER_SCAN_ERROR)")
fuser_commit = fuser_main.index("if (fuser_scan_may_signal(scan_result))")
fuser_recheck = fuser_main.index("fuser_pid_still_matches_target(", fuser_commit)
fuser_kill = fuser_main.index("kill(G.matched_pids[i].pid", fuser_recheck)
require(root_scan < scan_failed_override < inventory_gate < preflight <
        target_preflight < fuser_error < fuser_commit < fuser_recheck < fuser_kill and
        "if (match_status == 0)" in fuser_main[fuser_recheck:fuser_kill] and
        "if (match_status < 0)" in fuser_main[fuser_recheck:fuser_kill] and
        'printf("%d ", (int)G.matched_pids[i].pid)' in fuser_main and
        "ssize_t length = read(" in reader and
        "process scan incomplete; no processes signalled" in fuser_main,
        "fuser must revalidate target ownership for all candidates before signalling and immediately before each signal")
require('#include "procps_pidlist_policy.h"' in FUSER and
        "procps_pidlist_inventory_counts_pid(pid, G.mypid)" in fuser_pid_case and
        "fuser_scan_require_non_init_inventory" in FUSER_POLICY and
        "if (result == FUSER_SCAN_ERROR || non_init_pid_seen)" in FUSER_POLICY and
        "test_empty_or_pid1_only_procfs_inventory_is_incomplete" in FUSER_TEST,
        "fuser must reject empty and PID-1-only procfs views")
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

start_stop_main = body(START_STOP_DAEMON, "static void do_procinit(")
pidfile_gate = start_stop_main.index("if (pidfile)")
pidfile_return = start_stop_main.index("return;", pidfile_gate)
proc_open = start_stop_main.index('xopendir("/proc")', pidfile_return)
readdir_call = start_stop_main.index("start_stop_daemon_readdir_next(procdir, &entry)", proc_open)
entry_error = start_stop_main.index("if (entry_status < 0)", readdir_call)
parse_pid = start_stop_main.index("bb_strtou(entry->d_name, &end, 10)", entry_error)
non_init_scan = start_stop_main.index(
    "if (procps_pidlist_inventory_counts_pid((pid_t)parsed_pid, getpid()))",
    parse_pid
)
non_init_mark = start_stop_main.index("non_init_pid_seen = 1;", non_init_scan)
check_pid = start_stop_main.index("check((pid_t)parsed_pid)", non_init_mark)
close_dir = start_stop_main.index("if (closedir(procdir) != 0", check_pid)
inventory_gate = start_stop_main.index(
    "if (!start_stop_daemon_inventory_is_complete(scan_error, non_init_pid_seen))",
    close_dir
)
empty_inventory = start_stop_main.index('bb_error_msg_and_die("nothing in /proc - not mounted?")', inventory_gate)
scan_failure = start_stop_main.index("""bb_perror_msg_and_die("can't scan /proc")""", empty_inventory)
require(pidfile_gate < pidfile_return < proc_open < readdir_call < entry_error <
        parse_pid < non_init_scan < non_init_mark < check_pid < close_dir <
        inventory_gate < empty_inventory < scan_failure,
        "start-stop-daemon must complete readdir/closedir and reject PID-1-only process inventories")
require("scan_error = errno ? errno : EIO;" in start_stop_main and
        "errno = scan_error;" in start_stop_main and
        "entry_status == 0" in start_stop_main and
        "parsed_pid > INT_MAX" in start_stop_main and
        "procps_pidlist_inventory_counts_pid((pid_t)parsed_pid, getpid())" in start_stop_main and
        "non_init_pid_seen = 1;" in start_stop_main and
        "saw_pid = 1;" not in start_stop_main and
        "entry = readdir(procdir)" not in start_stop_main and
        "if (errno) /* Stale entry" not in start_stop_main,
        "start-stop-daemon must preserve read/close errors and reject empty procfs scans")
require('#include "procps_pidlist_policy.h"' in START_STOP_DAEMON and
        "start_stop_daemon_inventory_is_complete(int scan_error, int non_init_pid_seen)" in SSDD_POLICY and
        "return scan_error == 0 && non_init_pid_seen != 0;" in SSDD_POLICY and
        "test_empty_or_pid1_only_inventory_is_incomplete" in SSDD_TEST,
        "start-stop-daemon must reject empty and PID-1-only /proc inventories")
require("START_STOP_DAEMON_READDIR_MAX_INTERRUPTS 8U" in SSDD_POLICY and
        "start_stop_daemon_readdir_next_with_callback" in SSDD_POLICY and
        "errno != EINTR" in SSDD_POLICY,
        "start-stop-daemon readdir policy must bound EINTR and propagate hard errors")
for token in ("test_transient_eintr_is_retried",
              "test_persistent_eintr_is_bounded",
              "test_hard_readdir_error_is_not_eof",
              "test_permission_error_is_not_eof",
              "test_clean_eof_clears_stale_errno",
              "BusyBox start-stop-daemon bounded readdir regression: PASS"):
    require(token in SSDD_TEST, f"start-stop-daemon regression must retain {token}")
for path in (
    "trunk/user/busybox/busybox-1.24.x/debianutils/start_stop_daemon.c",
    "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_readdir_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/start_stop_daemon_readdir_policy.c",
):
    quoted = f'"{path}"'
    push_paths = WORKFLOW.split("  push:", 1)[1].split("  pull_request:", 1)[0]
    pr_paths = WORKFLOW.split("  pull_request:", 1)[1].split("  workflow_dispatch:", 1)[0]
    require(quoted in push_paths and quoted in pr_paths,
            f"BusyBox host workflow must watch {path} on push and pull_request")
require("start_stop_daemon_readdir_policy.c" in WORKFLOW and
        "check_busybox_pidlist_scan.py" in WORKFLOW,
        "BusyBox workflow must compile the start-stop-daemon readdir test and run its source contract")


start_stop_read = body(START_STOP_DAEMON, "static ssize_t start_stop_daemon_read_proc_file(")
require("procps_open_with_retry" in start_stop_read and
        "procps_read_with_retry" in start_stop_read and
        "close_status" in start_stop_read and
        "close_error" in start_stop_read,
        "start-stop-daemon proc metadata reads must retry EINTR and preserve read/close errors")

legacy_guard_start = START_STOP_DAEMON.index("#ifdef OLDER_VERSION_OF_X")
modern_reader_start = START_STOP_DAEMON.index("static ssize_t start_stop_daemon_read_proc_file(")
legacy_guard_end = START_STOP_DAEMON.find("#endif", legacy_guard_start)
require(legacy_guard_end >= 0 and legacy_guard_end < modern_reader_start,
        "modern start-stop-daemon identity helpers must be outside the legacy-only block")

exec_source = START_STOP_DAEMON[modern_reader_start:]
exec_matcher = body(exec_source, "static int pid_is_exec(")
require("xmalloc_readlink" in exec_matcher and "return -1;" in exec_matcher and
        'start_stop_daemon_read_proc_file(pid, "cmdline"' in exec_matcher,
        "start-stop-daemon executable matching must propagate hard readlink/cmdline errors")
for signature in ("static int pid_is_name(", "static int pid_is_user("):
    matcher = body(START_STOP_DAEMON, signature)
    if signature == "static int pid_is_name(":
        # Name matching delegates procfs parsing and errno classification to
        # start_stop_daemon_read_comm(); the matcher propagates its 0/-1 status.
        metadata_reader = body(
            START_STOP_DAEMON, "static int start_stop_daemon_read_comm("
        )
        require("return status;" in matcher and
                "start_stop_daemon_pid_metadata_result" in metadata_reader and
                "return -1;" in metadata_reader,
                f"{signature} must propagate disappearance and hard metadata errors from its comm reader")
    else:
        require("return -1;" in matcher and
                "start_stop_daemon_pid_metadata_result" in matcher,
                f"{signature} must distinguish disappearance from hard metadata errors")

start_stop_filters = body(START_STOP_DAEMON, "static int pid_matches_options(")
exec_filter = start_stop_filters.index("pid_is_exec(pid)")
name_filter = start_stop_filters.index("pid_is_name(pid)")
user_filter = start_stop_filters.index("pid_is_user(pid)")
require(exec_filter < name_filter < user_filter and
        "if (status <= 0)" in start_stop_filters and
        "errno = 0;" in start_stop_filters,
        "start-stop-daemon must evaluate each requested executable/name/owner filter and propagate hard metadata errors")

start_stop_check = body(START_STOP_DAEMON, "static int check(")
require("procps_read_pid_start_time" in start_stop_check and
        "pid_matches_options(pid)" in start_stop_check and
        "procps_pid_generation_is_current" in start_stop_check and
        "start_stop_daemon_pid_generation_result" in start_stop_check and
        "p->start_time = start_time;" in start_stop_check,
        "start-stop-daemon must stage PID/start_time only after complete metadata and generation validation")

start_stop_candidate = body(START_STOP_DAEMON, "static int check_candidate(")
require("pid_matches_options(candidate->pid)" in start_stop_candidate and
        "candidate->start_time" in start_stop_candidate and
        "procps_pid_generation_is_current" in start_stop_candidate and
        "start_stop_daemon_match_result" in start_stop_candidate,
        "start-stop-daemon must recheck the complete match predicate against the pinned generation")
start_stop_procinit = body(START_STOP_DAEMON, "static void do_procinit(")
require("check_status = check((pid_t)parsed_pid);" in start_stop_procinit and
        "if (check_status < 0)" in start_stop_procinit and
        start_stop_procinit.index("if (check_status < 0)") <
        start_stop_procinit.index("closedir(procdir)"),
        "start-stop-daemon must abort an incomplete per-PID inventory before stopping")
start_stop_stop = body(START_STOP_DAEMON, "static int do_stop(")
first_signal = start_stop_stop.index("kill(p->pid, TEST ? 0 : signal_nr)")
require(start_stop_stop.index("Complete the identity preflight") <
        start_stop_stop.index("check_candidate(p)") <
        first_signal and
        start_stop_stop.count("check_candidate(p)") >= 2 and
        "cannot verify process" in start_stop_stop,
        "start-stop-daemon must preflight all process filters and revalidate each selected match immediately before signalling")

require('#include "start_stop_daemon_stop_policy.h"' in START_STOP_DAEMON and
        "int stop_error = 0;" in start_stop_stop and
        "START_STOP_DAEMON_STOP_NO_MATCH" in start_stop_stop and
        start_stop_stop.count("START_STOP_DAEMON_STOP_ERROR") >= 2 and
        "start_stop_daemon_stop_record_error" in start_stop_stop and
        "start_stop_daemon_stop_result(killed, stop_error)" in start_stop_stop and
        start_stop_stop.index("start_stop_daemon_stop_result(killed, stop_error)") <
            start_stop_stop.index("if (!QUIET && killed)") and
        "signal_error == ESRCH" in SSDD_STOP_POLICY and
        "errno = first_error;" in SSDD_STOP_POLICY,
        "start-stop-daemon must report partial signal delivery and hard identity failures instead of success")
for token in (
    "start_stop_daemon_stop_record_error",
    "start_stop_daemon_stop_result",
    "start_stop_daemon_stop_exit_status",
    "test_partial_signal_failure_is_not_success",
    "test_oknodo_only_suppresses_no_match",
    "test_vanished_process_is_not_a_signal_error",
    "BusyBox start-stop-daemon complete signal delivery result regression: PASS",
):
    require(token in SSDD_STOP_TEST, f"start-stop-daemon stop-result regression must retain {token}")
stop_main = body(START_STOP_DAEMON, "int start_stop_daemon_main(int argc UNUSED_PARAM, char **argv)")
require("start_stop_daemon_stop_exit_status(i, !!(opt & OPT_OKNODO))" in stop_main,
        "--oknodo must suppress only an empty match set, not operational stop errors")
require("unsigned long long start_time;" in
        START_STOP_DAEMON.split("struct pid_list", 1)[1].split("};", 1)[0],
        "start-stop-daemon candidate records must retain PID generation")

procps_reader = body(PROCPS, "int FAST_FUNC procps_read_pid_start_time(")
require("procps_open_with_retry" in procps_reader and
        "procps_read_with_retry" in procps_reader and
        "procps_stat_pid_start_time" in procps_reader and
        "close_status" in procps_reader,
        "shared PID-generation reader must remain bounded, close-aware and PID-bound")
require("procps_read_pid_start_time(unsigned int pid, unsigned long long *start_time) FAST_FUNC" in API and
        "unsigned long long start_time;" in BOOTCHARTD and
        "unsigned long long start_time;" in MDEV and
        "unsigned long long start_time;" in IFPLUGD and
        "unsigned long long start_time;" in KILL and
        "unsigned long long start_time;" in PGREP and
        "unsigned long long start_time;" in FIND_PID and
        "unsigned long long start_time;" in START_STOP_DAEMON and
        "unsigned long long *start_time" in HALT and
        "unsigned long long linuxrc_start_time;" in HALT,
        "shared PID-generation reader and all staged consumer snapshots must preserve the full 64-bit counter")
ps_etime = body(PS, "static void func_etime(")
require("unsigned long long mm;" in ps_etime and '"%3llu:%02u"' in ps_etime,
        "ps elapsed-time rendering must keep the full 64-bit start_time value")

procps_scan_body = body(PROCPS, "procps_status_t* FAST_FUNC procps_scan(")
uid_scan = procps_scan_body[
    procps_scan_body.index("if (flags & PSSCAN_UIDGID)"):
    procps_scan_body.index("/* These are all retrieved from proc/NN/stat")
]
stat_scan_start = procps_scan_body.index(
    "/* These are all retrieved from proc/NN/stat"
)
stat_scan = procps_scan_body[stat_scan_start:
    procps_scan_body.index("#if ENABLE_FEATURE_TOPMEM", stat_scan_start)]
smaps_scan_start = procps_scan_body.index("if (flags & PSSCAN_SMAPS)")
smaps_scan = procps_scan_body[smaps_scan_start:
    procps_scan_body.index("#endif /* TOPMEM */", smaps_scan_start)]
status_scan_start = procps_scan_body.index("if (flags & PSSCAN_RUIDGID)")
status_scan = procps_scan_body[status_scan_start:
    procps_scan_body.index("#endif /* PS_ADDITIONAL_COLUMNS */", status_scan_start)]
exe_scan = procps_scan_body[
    procps_scan_body.index("if (flags & PSSCAN_EXE)"):
    procps_scan_body.index("/* Note: if /proc/PID/cmdline is empty")
]
cmdline_scan = procps_scan_body[
    procps_scan_body.index("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))"):
    procps_scan_body.index("#endif", procps_scan_body.index("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))"))
]
require("procps_scan_error_is_gone" in PROCPS_IO_POLICY and
        "return error == ENOENT || error == ESRCH;" in PROCPS_IO_POLICY and
        "test_only_vanished_process_errors_are_skippable" in PROCPS_IO_TEST and
        procps_scan_body.count("procps_scan_error_is_gone(") >= 10 and
        "procps_scan_fail(sp, stat_error)" in uid_scan and
        "procps_scan_error_is_gone(stat_error)" in uid_scan and
        "procps_scan_error_is_gone(read_error)" in stat_scan and
        "procps_scan_fail(sp, read_error)" in stat_scan and
        "procps_scan_error_is_gone(smaps_error)" in smaps_scan and
        "procps_scan_fail(sp, smaps_error)" in smaps_scan and
        "procps_scan_error_is_gone(status_error)" in status_scan and
        "procps_scan_fail(sp, status_error)" in status_scan and
        "procps_scan_error_is_gone(exe_error)" in exe_scan and
        "procps_scan_fail(sp, exe_error)" in exe_scan and
        "procps_scan_error_is_gone(read_error)" in cmdline_scan and
        "procps_scan_fail(sp, read_error)" in cmdline_scan,
        "procps per-PID I/O must skip only vanished processes and fail closed on every unexpected metadata/read error")

require("if (cmdline_length == 0)" in cmdline_scan and
        "free(cmdline);" in cmdline_scan and
        "break; /* Empty cmdline is valid for kernel threads. */" in cmdline_scan and
        "test_bounded_record_accepts_empty_kernel_thread_cmdline" in PROCPS_IO_TEST,
        "an empty /proc/PID/cmdline is a valid kernel-thread record, not a failed scan")

stat_record_reader = body(PROCPS, "static int read_to_buf(")
argv_record_reader = body(PROCPS, "static int read_to_alloc_buf(")
require("procps_read_bounded_record_with" in stat_record_reader and
        "procps_system_read" in stat_record_reader and
        "close_status" in stat_record_reader and
        "EOVERFLOW" in PROCPS_IO_POLICY,
        "procps stat snapshots must collect short reads and reject truncated records")
require("procps_read_bounded_record_alloc_with" in argv_record_reader and
        "UINT16_MAX" in argv_record_reader and
        "procps_system_read" in argv_record_reader and
        "close_status" in argv_record_reader,
        "procps argv snapshots must grow safely and reject lengths outside argv_len")
for token in ("test_bounded_record_collects_short_reads",
              "test_bounded_record_accepts_exact_capacity",
              "test_bounded_record_rejects_overflow",
              "test_bounded_record_propagates_read_errors",
              "test_bounded_record_respects_uint16_argv_limit"):
    require(token in PROCPS_IO_TEST,
            f"bounded procfs record regression must retain {token}")
require('#include "../libbb/procps_io_policy.h"' in START_STOP_DAEMON,
        "start-stop-daemon must include shared bounded procfs I/O policy")

for token in ("test_metadata_error_classification",
              "test_match_result_classification",
              "start_stop_daemon_match_result(-1, EACCES)",
              "test_generation_error_classification",
              "start_stop_daemon_pid_generation_result(-1, EAGAIN)",
              "start_stop_daemon_pid_generation_result(-1, EACCES)",
              "BusyBox start-stop-daemon PID identity policy regression: PASS"):
    require(token in SSDD_PID_TEST, f"start-stop-daemon identity regression must retain {token}")
require("start_stop_daemon_match_result" in SSDD_PID_POLICY and
        "error == ENOENT || error == ESRCH" in SSDD_PID_POLICY and
        "status == -1" in SSDD_PID_POLICY and
        "error == EAGAIN" in SSDD_PID_POLICY,
        "start-stop-daemon policy must distinguish exit/reuse from hard errors")

for path in (
    "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_pid_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/start_stop_daemon_pid_policy.c",
    "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_exec_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/start_stop_daemon_exec_path_policy.c",
    "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_name_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/start_stop_daemon_name_policy.c",
):
    quoted = f'"{path}"'
    push_block = WORKFLOW[WORKFLOW.index("  push:"):WORKFLOW.index("  pull_request:")]
    pr_block = WORKFLOW[WORKFLOW.index("  pull_request:"):WORKFLOW.index("  workflow_dispatch:")]
    require(quoted in push_block and quoted in pr_block,
            f"BusyBox workflow must watch {path} on push and pull_request")
require("start_stop_daemon_pid_policy.c" in WORKFLOW and
        "check_busybox_pidlist_scan.py" in WORKFLOW,
        "BusyBox workflow must compile PID identity regression and run source contract")



pidfile_reader = body(START_STOP_DAEMON, "static int start_stop_daemon_read_pidfile(")
pidfile_open_reader = body(START_STOP_DAEMON, "static FILE *start_stop_daemon_open_pidfile(")
require("open(path, start_stop_daemon_pidfile_read_flags())" in pidfile_open_reader and
        "fdopen(fd, \"r\")" in pidfile_open_reader and
        "close(fd)" in pidfile_open_reader,
        "start-stop-daemon must open PID files without following symlinks or blocking on FIFOs")
require("start_stop_daemon_pidfile_read_flags" in SSDD_PID_POLICY and
        "O_RDONLY" in SSDD_PID_POLICY and "O_NOFOLLOW" in SSDD_PID_POLICY and
        "O_NONBLOCK" in SSDD_PID_POLICY and "O_NOCTTY" in SSDD_PID_POLICY,
        "pidfile reader flags must be read-only, no-follow, nonblocking and no-ctty")
pidfile_scan = body(START_STOP_DAEMON, "static void do_pidfile(")
require("start_stop_daemon_open_pidfile(pidfile)" in pidfile_scan and
        "fopen_for_read" not in pidfile_scan,
        "start-stop-daemon must use the no-follow nonblocking PID-file reader")
require("fstat(fileno(file), &sb)" in pidfile_reader and
        "start_stop_daemon_pidfile_file_result" in pidfile_reader and
        "S_ISREG(sb.st_mode)" in pidfile_reader and
        "return 1;" in pidfile_reader,
        "start-stop-daemon must preserve non-regular pidfile targets after strict parsing")
require("if (status == 0)" in pidfile_scan and
        "status = check((pid_t)pid);" in pidfile_scan,
        "start-stop-daemon must only match a successfully parsed regular-file PID")
require("start_stop_daemon_pidfile_file_result(0, EACCES)" in SSDD_PID_TEST,
        "pidfile file-type regression must cover hard fstat errors")
require("fgetc(file)" in pidfile_reader and
        "ferror(file)" in pidfile_reader and
        "fclose(file)" in pidfile_reader and
        "EOVERFLOW" in pidfile_reader and
        "start_stop_daemon_pidfile_parse" in pidfile_reader,
        "start-stop-daemon pidfile reads must be bounded, strict and close-error-aware")
require("start_stop_daemon_read_pidfile(f, &pid)" in pidfile_scan and
        "can't read pidfile" in pidfile_scan and
        "fscanf(" not in pidfile_scan,
        "start-stop-daemon must reject malformed or incomplete PID files before treating them as no match")
for token in ("test_pidfile_parser_boundaries",
              "expect_pidfile_invalid", "123garbage",
              "embedded_nul", "INT_MAX"):
    require(token in SSDD_PID_TEST,
            f"start-stop-daemon pidfile policy regression must retain {token}")
require("start_stop_daemon_pidfile_parse" in SSDD_PID_POLICY and
        "value > ((unsigned int)INT_MAX - digit) / 10U" in SSDD_PID_POLICY,
        "pidfile parser must reject non-decimal, zero and overflowing PID values")

pid_policy_parser = SSDD_PID_POLICY.index("static inline int start_stop_daemon_pidfile_parse(")
pid_policy_guard_end = SSDD_PID_POLICY.rfind("#endif")
require(SSDD_PID_POLICY.startswith("#ifndef START_STOP_DAEMON_PID_POLICY_H") and
        pid_policy_parser < pid_policy_guard_end and
        SSDD_PID_POLICY.rstrip().endswith("#endif /* START_STOP_DAEMON_PID_POLICY_H */"),
        "all start-stop-daemon PID policy helpers must remain protected by the include guard")
require(SSDD_PID_TEST.count('#include "start_stop_daemon_pid_policy.h"') == 2,
        "PID policy regression must prove that repeated inclusion is safe")



pidfile_writer = body(START_STOP_DAEMON, "static void start_stop_daemon_write_pidfile(")
pidfile_open = pidfile_writer.index("fd = open(path, start_stop_daemon_pidfile_open_flags(), 0644)")
pidfile_fstat = pidfile_writer.index("fstat(fd, &sb)")
pidfile_regular = pidfile_writer.index("S_ISREG(sb.st_mode)")
pidfile_truncate = pidfile_writer.index("ftruncate(fd, 0)")
pidfile_write = pidfile_writer.index("full_write(fd, buf, length)")
require("O_TRUNC" not in pidfile_writer[pidfile_writer.index("fd = open("):pidfile_writer.index(";", pidfile_writer.index("fd = open("))] and
        pidfile_open < pidfile_fstat < pidfile_regular < pidfile_truncate < pidfile_write,
        "start-stop-daemon must inspect the opened target before truncating an existing pidfile")
require("start_stop_daemon_pidfile_open_flags" in SSDD_PID_POLICY and
        "O_NOFOLLOW" in SSDD_PID_POLICY and "O_NONBLOCK" in SSDD_PID_POLICY,
        "start-stop-daemon pidfile open must reject symlinks and avoid blocking on special files")
for token in ("test_pidfile_open_policy", "start_stop_daemon_pidfile_read_flags", "O_NOFOLLOW", "O_NONBLOCK",
              "mkfifo", "symlink(target, link_path)", 'open("/dev/null"'):
    require(token in SSDD_PID_TEST,
            f"start-stop-daemon pidfile open regression must retain {token}")
require("fstat(fd, &sb)" in pidfile_writer and
        "S_ISREG(sb.st_mode)" in pidfile_writer and
        "sb.st_uid == geteuid()" in pidfile_writer and
        "sb.st_nlink == 1" in pidfile_writer and
        "(sb.st_mode & 022) != 0" in pidfile_writer and
        "start_stop_daemon_pidfile_write_target_result" in pidfile_writer and
        "full_write(fd, buf, length)" in pidfile_writer and
        "close(fd)" in pidfile_writer and
        "start_stop_daemon_pidfile_write_result" in pidfile_writer and
        "remove_pidfile(path)" in pidfile_writer,
        "start-stop-daemon -m must validate owner/link/mode before truncating and roll back partial writes")
require("O_NOCTTY" in SSDD_PID_POLICY and
        "O_NOFOLLOW" in SSDD_PID_POLICY and
        "O_NONBLOCK" in SSDD_PID_POLICY,
        "PID-file opens must reject symlinks, avoid FIFO blocking and not acquire a controlling terminal")
for token in ("test_pidfile_write_target_policy", "sb.st_uid == geteuid()", "sb.st_nlink == 1"):
    require(token in SSDD_PID_TEST or token in START_STOP_DAEMON,
            f"pidfile write target regression must retain {token}")
start_stop_start = body(START_STOP_DAEMON, "int start_stop_daemon_main(int argc UNUSED_PARAM, char **argv)")
parse_chuid = start_stop_start.index("parse_chown_usergroup_or_die(&ugid, chuid)")
parse_nice = start_stop_start.index("nicelevel = xatoi_range", parse_chuid)
background_start = start_stop_start.index("if (opt & OPT_BACKGROUND)")
publish_pid = start_stop_start.index("start_stop_daemon_write_pidfile(pidfile)", background_start)
require(parse_chuid < parse_nice < background_start < publish_pid,
        "start-stop-daemon must validate --chuid and --nicelevel before backgrounding so the caller receives input errors")
supplementary_groups_start = start_stop_start.index(
    "start_stop_daemon_prepare_supplementary_groups(", publish_pid
)
end_group_database = start_stop_start.index("endgrent()", supplementary_groups_start)
setgid_start = start_stop_start.index("setgid(group_id)", end_group_database)
setuid_start = start_stop_start.index("setuid(ugid.uid)", setgid_start)
require(supplementary_groups_start < end_group_database < setgid_start < setuid_start,
        "start-stop-daemon must replace supplementary groups and close NSS state before changing primary credentials")
nice_read = start_stop_start.index("current_priority = getpriority(PRIO_PROCESS, 0)", setuid_start)
nice_classify = start_stop_start.index("start_stop_daemon_getpriority_error(", nice_read)
nice_cleanup = start_stop_start.index("remove_pidfile(pidfile)", nice_classify)
nice_failure = start_stop_start.index('bb_perror_msg_and_die("getpriority")', nice_cleanup)
nice_apply = start_stop_start.index("setpriority(PRIO_PROCESS, 0, prio)", nice_failure)
exec_call = start_stop_start.index("execvp(startas, argv)", nice_apply)
require("errno = 0;" in start_stop_start[nice_read - 100:nice_read] and
        "current_priority + nicelevel" in start_stop_start[nice_apply - 100:nice_apply],
        "start-stop-daemon must disambiguate getpriority's valid -1 return before applying the requested nice value")
exec_cleanup = start_stop_start.index("remove_pidfile(pidfile)", exec_call)
exec_failure = start_stop_start.index("bb_perror_msg_and_die(\"can't execute", exec_cleanup)
require(background_start < publish_pid < setgid_start < setuid_start <
        nice_read < nice_classify < nice_cleanup < nice_failure < nice_apply <
        exec_call < exec_cleanup < exec_failure,
        "start-stop-daemon must validate start options before pidfile publication and roll back post-publication failures")
for operation in ("setgid", "setuid", "getpriority", "setpriority"):
    failure = start_stop_start.index(f'bb_perror_msg_and_die("{operation}')
    require("remove_pidfile(pidfile)" in start_stop_start[failure - 220:failure],
            f"start-stop-daemon must attempt pidfile cleanup when {operation} fails")
require("start_stop_daemon_pidfile_write_result" in SSDD_PID_POLICY and
        "written >= 0 && written == expected" in SSDD_PID_POLICY and
        "start_stop_daemon_getpriority_error" in SSDD_PID_POLICY and
        "start_stop_daemon_getpriority_error(-1, EACCES) == EACCES" in SSDD_PID_TEST and
        "start_stop_daemon_getpriority_error(-1, 0) == 0" in SSDD_PID_TEST,
        "pidfile writer must reject short writes and normalize error-less failures")

start_stop_lookup = body(START_STOP_DAEMON, "static struct pid_list *find_current_proc(")
lookup_recheck = start_stop_lookup.index("check_candidate(p)")
lookup_current = start_stop_lookup.index("if (result > 0)", lookup_recheck)
lookup_return = start_stop_lookup.index("return p;", lookup_current)
lookup_error = start_stop_lookup.index("if (result < 0)", lookup_return)
lookup_die = start_stop_lookup.index("bb_perror_msg_and_die", lookup_error)
require(lookup_recheck < lookup_current < lookup_return < lookup_error < lookup_die,
        "start-stop-daemon -S must revalidate match filters and pinned PID generations, failing closed on unreadable metadata")

start_stop_main = body(START_STOP_DAEMON, "int start_stop_daemon_main(int argc UNUSED_PARAM, char **argv)")
main_scan = start_stop_main.index("do_procinit();")
main_stop = start_stop_main.index("if (opt & CTX_STOP)", main_scan)
main_lookup = start_stop_main.index("already_running = find_current_proc();", main_stop)
main_match = start_stop_main.index("if (already_running)", main_lookup)
require(main_scan < main_stop < main_lookup < main_match and
        "already_running->pid" in start_stop_main and
        "if (G.found_procs)" not in start_stop_main,
        "start-stop-daemon -S must not treat a stale non-empty PID list as a live daemon")

for token in ("test_generation_result_clears_expected_races",
              "errno = EAGAIN;", "assert(errno == 0);",
              "assert(errno == EIO);"):
    require(token in SSDD_PID_TEST,
            f"start-stop-daemon generation policy regression must retain {token}")
require("errno = 0;" in SSDD_PID_POLICY and
        "errno = error ? error : EIO;" in SSDD_PID_POLICY,
        "expected PID races must clear errno and unexpected generation errors must remain actionable")


exec_matcher_start = START_STOP_DAEMON.rfind("static int pid_is_exec(pid_t pid)")
if exec_matcher_start < 0:
    raise SystemExit("BusyBox procps PID-list contract: FAIL: start-stop-daemon exec matcher is missing")
exec_matcher = body(
    START_STOP_DAEMON[exec_matcher_start:],
    "static int pid_is_exec(pid_t pid)"
)
first_exe_read = exec_matcher.index("exelink = xmalloc_readlink(buf)")
verified_exe_read = exec_matcher.index(
    "verified_exelink = xmalloc_readlink(buf)", first_exe_read + 1)
stable_policy = exec_matcher.index(
    "start_stop_daemon_exec_path_snapshot_result(", verified_exe_read)
stable_positive = exec_matcher.index("if (stable_match == 1)", stable_policy)
cmdline_fallback = exec_matcher.index('strcpy(procname, "cmdline")')
require('#include "start_stop_daemon_exec_policy.h"' in START_STOP_DAEMON and
        first_exe_read < verified_exe_read < stable_policy < stable_positive <
        cmdline_fallback and "if (match)" not in exec_matcher[:verified_exe_read] and
        "if (stable_match < 0)" in exec_matcher[stable_policy:cmdline_fallback],
        "start-stop-daemon -x must double-read before classifying either executable match or nonmatch")
require("if (error == ENOENT || error == ESRCH)" in exec_matcher and
        "errno = error;" in exec_matcher and
        "free(exelink);" in exec_matcher and
        "free(verified_exelink);" in exec_matcher,
        "start-stop-daemon must classify vanished executable targets and release both snapshots")
require("strcmp(first_path, verified_path) != 0" in SSDD_EXEC_POLICY and
        "errno = EAGAIN;" in SSDD_EXEC_POLICY and
        "return strcmp(verified_path, expected_path) == 0 ? 1 : 0;" in SSDD_EXEC_POLICY,
        "start-stop-daemon executable snapshot policy must reject unstable targets")
for token in ("test_stable_expected_executable_matches",
              "test_stable_other_executable_does_not_match",
              "test_execve_between_reads_is_unknown",
              "test_execve_from_nonmatching_to_expected_is_unknown",
              "test_invalid_snapshot_arguments_are_rejected"):
    require(token in SSDD_EXEC_TEST,
            f"start-stop-daemon executable snapshot regression must retain {token}")


name_reader = body(START_STOP_DAEMON, "static int start_stop_daemon_read_comm(")
name_matcher_start = START_STOP_DAEMON.rfind("static int pid_is_name(pid_t pid)")
if name_matcher_start < 0:
    raise SystemExit("BusyBox procps PID-list contract: FAIL: start-stop-daemon name matcher is missing")
name_matcher = body(START_STOP_DAEMON[name_matcher_start:], "static int pid_is_name(pid_t pid)")
first_comm_read = name_matcher.index("start_stop_daemon_read_comm(pid, buf")
verified_comm_read = name_matcher.index("start_stop_daemon_read_comm(", first_comm_read + 1)
name_policy_call = name_matcher.index("start_stop_daemon_name_snapshot_result(", verified_comm_read)
name_length_check = name_reader.index(
    "start_stop_daemon_name_comm_length_result(")
name_unknown_return = name_reader.index(
    "if (name_length_status < 0)", name_length_check)
name_publish = name_reader.index("*comm = p", name_unknown_return)
require("strrchr(++p, ')')" in name_reader and
        "strlen(p)" in name_reader[name_length_check:name_unknown_return] and
        "strlen(cmdname)" in name_reader[name_length_check:name_unknown_return] and
        "COMM_LEN - 1U" in name_reader[name_length_check:name_unknown_return] and
        name_length_check < name_unknown_return < name_publish and
        first_comm_read < verified_comm_read < name_policy_call and
        "strcmp(comm, cmdname)" not in name_matcher,
        "start-stop-daemon --name must reject ambiguous full-width comm names and double-read positive matches")
require("strcmp(first_name, verified_name) != 0" in SSDD_NAME_POLICY and
        "errno = EAGAIN;" in SSDD_NAME_POLICY and
        "return strcmp(verified_name, expected_name) == 0 ? 1 : 0;" in SSDD_NAME_POLICY and
        "expected_length == max_comm_length" in SSDD_NAME_POLICY and
        "errno = EOVERFLOW;" in SSDD_NAME_POLICY and
        "errno = EPROTO;" in SSDD_NAME_POLICY,
        "start-stop-daemon name snapshot and 15-byte truncation policies must fail closed")
for token in ("test_stable_expected_process_name_matches",
              "test_stable_other_process_name_does_not_match",
              "test_execve_name_change_is_unknown",
              "test_invalid_snapshot_arguments_are_rejected",
              "test_short_comm_length_is_unambiguous",
              "test_full_comm_cannot_match_shorter_or_longer_name",
              "test_full_comm_and_full_expected_name_are_unknown",
              "test_invalid_comm_lengths_fail_closed",
              "test_execve_from_nonmatching_to_expected_name_is_unknown"):
    require(token in SSDD_NAME_TEST,
            f"start-stop-daemon process-name regression must retain {token}")

user_matcher = body(START_STOP_DAEMON, "static int pid_is_user(pid_t pid)")
first_user_stat = user_matcher.index("stat(buf, &sb)")
verified_user_stat = user_matcher.index("stat(buf, &verified_sb)", first_user_stat + 1)
user_snapshot_call = user_matcher.index("start_stop_daemon_user_snapshot_result(", verified_user_stat)
require(first_user_stat < verified_user_stat < user_snapshot_call and
        user_matcher.count("stat(buf, &") == 2 and
        "start_stop_daemon_pid_metadata_result(error)" in user_matcher and
        "errno = error;" in user_matcher,
        "start-stop-daemon --user must double-read procfs ownership and preserve disappearance/hard-error classification")
require("if (first_uid != verified_uid)" in SSDD_USER_POLICY and
        "errno = EAGAIN;" in SSDD_USER_POLICY and
        "verified_uid == expected_uid" in SSDD_USER_POLICY,
        "start-stop-daemon --user snapshot policy must reject credential changes")
for token in ("test_stable_expected_user_matches",
              "test_stable_other_user_does_not_match",
              "test_credential_change_between_reads_is_unknown"):
    require(token in SSDD_USER_TEST,
            f"start-stop-daemon user-credential regression must retain {token}")
require('#include "start_stop_daemon_user_policy.h"' in START_STOP_DAEMON and
        "include/start_stop_daemon_user_policy.h" in WORKFLOW and
        "libbb/tests/start_stop_daemon_user_policy.c" in WORKFLOW and
        "start-stop-daemon stable user-credential fencing" in WORKFLOW,
        "start-stop-daemon user-credential regression must run in the BusyBox workflow")



ifplugd_read_pid = body(IFPLUGD, "static NOINLINE pid_t read_pid(")
ifplugd_identity = body(IFPLUGD, "static int ifplugd_pidfile_process_matches(")
ifplugd_main = body(IFPLUGD, "int ifplugd_main(")
argv_policy = body(NAME_POLICY, "procps_argv_option_value_matches(")
argv_identity = body(FIND_PID, "int FAST_FUNC procps_pid_argv_option_matches(")
require("bb_strtoul(buf, &end, 10)" in ifplugd_read_pid and
        "value > (unsigned long)INT_MAX" in ifplugd_read_pid and
        "if (*end != '\\0')" in ifplugd_read_pid and
        "errno == ENOENT" in ifplugd_read_pid and
        "procps_read_pid_start_time" in ifplugd_identity and
        "procps_pid_argv_option_matches" in ifplugd_identity and
        '"ifplugd", "-i", G.iface, "eth0"' in ifplugd_identity,
        "ifplugd PID-file resolution must reject malformed data and verify PID generation plus interface")
require("procps_argv_option_value_matches" in argv_identity and
        argv_identity.count("procps_name_read_stat(") == 3 and
        argv_identity.count('procps_name_read_file(pid, "cmdline"') == 2 and
        "start_before == expected_start_time" in argv_identity and
        "start_middle == expected_start_time" in argv_identity and
        "start_after == expected_start_time" in argv_identity and
        "cmdline_before_length == cmdline_after_length" in argv_identity and
        "strcmp(comm_before, comm_middle)" in argv_identity,
        "ifplugd argv matcher must stabilize comm, cmdline and PID generation around procfs reads")
require("ifplugd_pidfile_process_matches(pid_from_pidfile)" in ifplugd_main and
        "kill(pid_from_pidfile, SIGINT)" in ifplugd_main and
        "if (pid_from_pidfile < 0)" in ifplugd_main and
        "kill(pid_from_pidfile, 0)" not in ifplugd_main,
        "ifplugd -k and duplicate start must not trust a PID-only pidfile")
require("test_ifplugd_interface_argument_matches" in NAME_TEST and
        "procps_argv_option_value_matches" in NAME_TEST and
        "strchr(\"rtudmx\"" in argv_policy,
        "ifplugd interface parsing must retain regression coverage for BusyBox argv forms and getopt behavior")
lsof_main = body(LSOF, "int lsof_main(int argc UNUSED_PARAM, char **argv UNUSED_PARAM)")
lsof_fd_append = lsof_main.index("lsof_fd_path_append(name, sizeof(name), baseofs, entry->d_name)")
lsof_fd_readlink = lsof_main.index("fdlink = xmalloc_readlink(name)")
require('#include "lsof_fd_path_policy.h"' in LSOF and
        '#include "procps_pidlist_policy.h"' in LSOF and
        "procps_pidlist_inventory_counts_pid(proc->pid, getpid())" in lsof and
        "safe_strncpy(name + baseofs, entry->d_name, 10)" not in LSOF and
        lsof_fd_append < lsof_fd_readlink and
        "scan_error = EIO;" in lsof_main and
        "if (entry->d_name[0] == '.')" in lsof_main,
        "lsof must validate and copy the complete numeric descriptor name before reading its procfs symlink")
require("fd_name[length] < '0' || fd_name[length] > '9'" in LSOF_FD_POLICY and
        "INT_MAX" in LSOF_FD_POLICY and
        "length >= path_size - baseofs" in LSOF_FD_POLICY and
        "memcpy(path + baseofs, fd_name, length + 1)" in LSOF_FD_POLICY and
        "test_nine_and_ten_digit_descriptors_are_not_truncated" in LSOF_FD_TEST and
        "test_fd_names_outside_int_range_are_rejected" in LSOF_FD_TEST and
        "test_path_capacity_is_checked_before_copy" in LSOF_FD_TEST,
        "lsof descriptor path policy must reject malformed/overflowing names and prove full-width bounded copying")

print("BusyBox procps, fuser and ifplugd fail-closed process contract: PASS")
