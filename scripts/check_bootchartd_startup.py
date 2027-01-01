#!/usr/bin/env python3
"""Check that bootchartd preserves the logger child's signal-handler readiness barrier."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BB / "init/bootchartd.c").read_text(encoding="utf-8")
POLICY = (BB / "include/bootchartd_start_policy.h").read_text(encoding="utf-8")
TEST = (BB / "init/tests/bootchartd_start_policy.c").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/bootchartd-readiness.yml").read_text(encoding="utf-8")

start = SOURCE.index("if (DO_SIGNAL_SYNC) {")
end = SOURCE.index("\n\t}", start) + len("\n\t}")
sync = SOURCE[start:end]
dump_start = SOURCE.index("static int dump_procs(")
dump_open = SOURCE.index('dir = opendir("/proc")', dump_start)
dump_classify = SOURCE.index("bootchartd_proc_directory_open_result(", dump_open)
dump_guard = SOURCE.index("if (proc_open_status <= 0)", dump_classify)
dump_readdir = SOURCE.index("readdir(dir)", dump_guard)
assert dump_open < dump_classify < dump_guard < dump_readdir
assert "if (proc_open_status < 0)" in SOURCE[dump_guard:dump_readdir]
assert "fputc('\\n', fp);" in SOURCE[dump_guard:dump_readdir]

wait_call = sync.index("waitpid(logger_pid, &wait_status, WUNTRACED)")
retry = sync.index("bootchartd_waitpid_should_retry(waited_pid, wait_error)")
ready = sync.index("bootchartd_logger_ready_result(")
resume = sync.index("kill(logger_pid, SIGCONT)")
assert wait_call < retry < ready < resume
assert "waitpid(logger_pid, NULL, WUNTRACED)" not in SOURCE
assert "if (kill(logger_pid, SIGCONT) != 0)" in sync
assert "bb_perror_msg_and_die(\"logger child did not reach ready state\")" in sync
assert "bb_perror_msg_and_die(\"cannot resume bootchartd logger\")" in sync

assert "wait_result < 0 && wait_error == EINTR" in POLICY
assert "WIFSTOPPED(wait_status)" in POLICY
assert "WSTOPSIG(wait_status) != SIGSTOP" in POLICY
assert "errno = EPROTO;" in POLICY
assert "open_error == ENOENT || open_error == ENOTDIR" in POLICY
for token in (
    "test_waitpid_retries_only_on_eintr",
    "test_logger_must_stop_before_continue",
    "test_wrong_child_or_missing_wait_result_is_rejected",
    "test_waitpid_failure_preserves_error",
    "test_invalid_logger_pid_is_rejected",
    "test_proc_directory_open_classification",
):
    assert token in TEST, f"missing bootchartd readiness regression: {token}"

for path in (
    ".github/workflows/bootchartd-readiness.yml",
    "scripts/check_bootchartd_startup.py",
    "trunk/user/busybox/busybox-1.24.x/init/bootchartd.c",
    "trunk/user/busybox/busybox-1.24.x/include/bootchartd_start_policy.h",
    "trunk/user/busybox/busybox-1.24.x/init/tests/bootchartd_start_policy.c",
):
    assert f'"{path}"' in WORKFLOW, f"missing exact-head workflow path: {path}"

finalize_start = SOURCE.index("static int finalize(")
archive_status = SOURCE.index("archive_status = system(", finalize_start)
archive_check = SOURCE.index("bootchartd_archive_status_ok(archive_status)", archive_status)
archive_failure = SOURCE.index("return EXIT_FAILURE;", archive_check)
archive_cleanup = SOURCE.index('unlink("header")', archive_status)
assert archive_status < archive_check < archive_failure < archive_cleanup
assert 'bb_error_msg("unarchived bootchart data retained in %s", tempdir)' in SOURCE
assert "return finalize(tempdir, cmd == CMD_START ? argv[2] : NULL, process_accounting);" in SOURCE
assert "test_archive_status_controls_cleanup" in TEST

command_start = SOURCE.index('if (cmd == CMD_START && argv[2])')
command_end = SOURCE.index("\n\t}", command_start) + len("\n\t}")
command_body = SOURCE[command_start:command_end]
child_wait = command_body.index("waitpid(pid, &child_wait_status, 0)")
child_retry = command_body.index("bootchartd_waitpid_should_retry(")
assert "child_wait_result, child_wait_error" in command_body
child_classify = command_body.index("bootchartd_child_wait_result(")
logger_stop = command_body.index("kill(logger_pid, SIGUSR1)")
assert child_wait < child_retry < child_classify < logger_stop
assert "waitpid(pid, NULL, 0)" not in SOURCE
assert "if (child_result != 0 || logger_result != 0)" in command_body
assert "can't wait for command child" in command_body
assert "can't stop bootchartd logger" in command_body
assert "wait_result != child_pid" in POLICY
assert "errno = EPROTO;" in POLICY
assert "test_command_child_wait_result" in TEST

print("BusyBox bootchartd logger readiness source contract: PASS")
