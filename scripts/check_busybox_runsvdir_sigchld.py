#!/usr/bin/env python3
"""Verify runsvdir preserves waitable SIGCHLD semantics for its signal script."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BB / "runit/runsvdir.c").read_text()
HEADER = (BB / "include/runsvdir_sigchld_policy.h").read_text()
TEST = (BB / "libbb/tests/runsvdir_sigchld_policy.c").read_text()
SIGNAL_HEADER = (BB / "include/runsvdir_signal_policy.h").read_text()
SIGNAL_TEST = (BB / "libbb/tests/runsvdir_signal_policy.c").read_text()
SCAN_HEADER = (BB / "include/runsvdir_scan_policy.h").read_text()
SCAN_TEST = (BB / "libbb/tests/runsvdir_scan_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/busybox-runsvdir-sigchld.yml").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"BusyBox runsvdir SIGCHLD contract: FAIL: {message}")


require('#include "../../include/runsvdir_sigchld_policy.h"' in TEST,
        "the host regression must include the production runsvdir policy header")
require('#include "runsvdir_sigchld_policy.h"' in SOURCE,
        "runsvdir must use the shared SIGCHLD/wait policy")
begin = SOURCE.index("runsvdir_sigchld_guard_begin(&guard)")
spawn = SOURCE.index("pid = spawn(opt_s_argv)", begin)
wait = SOURCE.index("runsvdir_wait_for_child(pid,", spawn)
end = SOURCE.index("runsvdir_sigchld_guard_end(&guard)", wait)
require(begin < spawn < wait < end,
        "SIGCHLD must be made waitable before spawn and restored after reaping")
require("while (wait(NULL) != pid)" not in SOURCE,
        "wait failures must not be ignored in an unbounded loop")
require("sigaction(SIGCHLD, NULL, &guard->previous)" in HEADER and
        "default_action.sa_handler = SIG_DFL" in HEADER and
        "sigaction(SIGCHLD, &guard->previous, NULL)" in HEADER,
        "the original SIGCHLD disposition must be restored after the script")
require("if (errno == EINTR)" in HEADER and
        "errno = ECHILD;" in HEADER,
        "wait retries must distinguish interruptions from terminal errors")
require("child_reaped_fn(waited, status, child_context);" in HEADER and
        "if (waited == child)" in HEADER,
        "wait() results for non-script children must be reported instead of silently discarded")
require("#define RUNSVDIR_MAX_WAITPID_EINTR_RETRIES 8" in HEADER and
        "interruptions >= RUNSVDIR_MAX_WAITPID_EINTR_RETRIES" in HEADER,
        "script wait must cap repeated EINTR retries")
callbackStart = SOURCE.index("static void runsvdir_record_reaped_child(")
callbackEnd = SOURCE.index("\n}\n", callbackStart) + 3
callbackBody = SOURCE[callbackStart:callbackEnd]
require("sv[i].pid = 0;" in callbackBody and "*need_rescan = 1;" in callbackBody and
        "runsvdir_wait_for_child(pid," in SOURCE and
        "runsvdir_record_reaped_child, &need_rescan" in SOURCE,
        "reaped runsv children must clear their service PID and schedule a rescan")
for token in (
    "test_wait_reports_other_reaped_children_to_service_tracker",
    "test_wait_bounds_repeated_interruptions",
    "test_wait_returns_non_eintr_errors",
    "test_ignored_sigchld_is_temporarily_waitable",
    "test_guard_rejects_invalid_state",
):
    require(token in TEST, f"GNU89 regression must retain {token}")

require('#include "runsvdir_scan_policy.h"' in SOURCE,
        "runsvdir must use the fail-closed directory-stat policy")
require('#include "../../include/runsvdir_scan_policy.h"' in SCAN_TEST,
        "the host scan regression must compile the production policy header")
require("test_disappeared_directory_entries_are_absent" in SCAN_TEST and
        "test_uncertain_stat_errors_abort_the_directory_scan" in SCAN_TEST,
        "directory scan policy regression must cover disappearance and uncertain errors")
require("runsvdir_removed_service_signal_complete" in SCAN_HEADER and
        "test_removed_service_is_retained_when_termination_is_unconfirmed" in SCAN_TEST and
        "test_removed_service_is_released_after_signal_or_esrch" in SCAN_TEST,
        "removed-service signal completion policy must have positive and fail-closed regression coverage")
require("runsvdir_keep_rescan_pending" in SCAN_HEADER and
        "test_root_directory_access_failure_keeps_rescan_pending" in SCAN_TEST,
        "service-root access loss must have retry-latch regression coverage")
require("runsvdir_spawn_result_needs_rescan" in SCAN_HEADER and
        "test_failed_runsv_spawn_keeps_rescan_pending" in SCAN_TEST,
        "failed or deferred runsv launches must have retry-latch regression coverage")
compact_source = "".join(SOURCE.split())
retry_update = "need_rescan=runsvdir_keep_rescan_pending(root_access_status,need_rescan);"
spawn_start = SOURCE.index("sv[i].pid = runsv(d->d_name);")
spawn_end = SOURCE.index("next_dentry:", spawn_start)
spawn_block = "".join(SOURCE[spawn_start:spawn_end].split())
require("if(runsvdir_spawn_result_needs_rescan(sv[i].pid))need_rescan=1;" in spawn_block,
        "a failed or deferred runsv launch must schedule a retry despite unchanged directory metadata")
require(compact_source.count(retry_update) == 2 and
        'root_access_status = stat(svdir, &s);' in SOURCE and
        'root_access_status = chdir(svdir);' in SOURCE,
        "failed service-root stat and chdir must preserve the rescan latch")
for access_error in (
    'warn2_cannot("change directory to ", svdir);',
    'warn2_cannot("stat ", svdir);',
):
    error_at = SOURCE.index(access_error)
    branch_start = SOURCE.rfind("} else {", 0, error_at)
    branch_source = "".join(SOURCE[branch_start:error_at].split())
    require(branch_start >= 0 and retry_update in branch_source,
            "both service-root access failures must schedule retry before logging")
stat_start = SOURCE.index('if (stat(d->d_name, &s) == -1)')
stat_end = SOURCE.index("if (!S_ISDIR(s.st_mode))", stat_start)
stat_block = SOURCE[stat_start:stat_end]
require("int stat_error = errno;" in stat_block and
        "runsvdir_stat_error_is_absent(stat_error)" in stat_block,
        "do_rescan must distinguish a vanished entry from an incomplete stat")
require("closedir(dir);" in stat_block and "errno = stat_error;" in stat_block and
        "return 1;" in stat_block,
        "an uncertain stat failure must close the directory and request a rescan")
teardown = SOURCE.index("/* Send SIGTERM to runsv whose directories", stat_end)
require(stat_block.index("return 1;") < teardown,
        "an incomplete directory inventory must abort before stale services are terminated")
signal_start = SOURCE.index("signal_status = kill(sv[i].pid, SIGTERM);", teardown)
signal_end = SOURCE.index("svnum--;", signal_start)
signal_block = SOURCE[signal_start:signal_end]
require("runsvdir_removed_service_signal_complete(" in signal_block and
        "need_rescan = 1;" in signal_block and
        "signal_error" in signal_block and "continue;" in signal_block,
        "a failed SIGTERM must retain the tracked runsv and request a retry")

require('#include "runsvdir_signal_policy.h"' in SOURCE,
        "runsvdir must use the pending-event policy")
require('#include "../../include/runsvdir_signal_policy.h"' in SIGNAL_TEST,
        "the regression must compile the production signal policy")
require("libbb/tests/runsvdir_signal_policy.c" in WORKFLOW and
        "busybox-runsvdir-signal" in WORKFLOW,
        "CI must compile and execute the pending-control-signal regression")
require("typedef volatile sig_atomic_t runsvdir_signal_flags;" in SIGNAL_HEADER,
        "signal communication must use volatile sig_atomic_t")
require("action.sa_mask = *handled_signals;" in SOURCE and
        "sigprocmask(SIG_BLOCK, handled_signals, &previous_mask)" in SOURCE,
        "managed handlers must not nest while updating pending bits")
require("runsvdir_take_pending_signals_with(" in SOURCE and
        "while (received_signals != 0)" in SOURCE,
        "the main loop must atomically take and individually dispatch events")
require("if (runsvdir_pending_signals)" in SOURCE and "if (bb_got_signal)" not in SOURCE,
        "service respawn must observe the applet-local pending control flags")
require("sig = bb_got_signal" not in SOURCE and "bb_got_signal = 0" not in SOURCE,
        "runsvdir must not read and clear the unprotected global signal slot")
for path in (
    "trunk/user/busybox/busybox-1.24.x/include/runsvdir_signal_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/runsvdir_signal_policy.c",
):
    require(WORKFLOW.count('"' + path + '"') == 2, "workflow filters must include " + path)
for path in (
    "trunk/user/busybox/busybox-1.24.x/include/runsvdir_scan_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/runsvdir_scan_policy.c",
):
    require(WORKFLOW.count('"' + path + '"') == 2,
            "workflow filters must include " + path)

for token in (
    "test_distinct_signals_accumulate_without_overwrite",
    "test_signal_after_restore_remains_pending",
    "test_block_failure_preserves_pending_signals",
    "test_restore_failure_requeues_captured_signals",
    "test_newer_signal_survives_restore_failure",
    "test_invalid_signals_and_arguments_fail_closed",
):
    require(token in SIGNAL_TEST, "missing pending-event regression: " + token)

print("BusyBox runsvdir directory scan, SIGCHLD and control-signal integration: PASS")
