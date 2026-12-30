#!/usr/bin/env python3
"""Verify _eval never executes a command after failed output redirection."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
shared = ROOT / "trunk/user/shared/src"
source = (shared / "shutils.c").read_text()
regression = (shared / "tests/shutils_eval_redirect_policy.c").read_text()


def body(text: str, marker: str) -> str:
    start = text.find(marker)
    if start < 0:
        raise AssertionError(f"missing source marker: {marker}")
    brace = text.find("{", start)
    depth = 0
    for position in range(brace, len(text)):
        if text[position] == "{":
            depth += 1
        elif text[position] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:position]
    raise AssertionError(f"unterminated function: {marker}")


try:
    assert '#include "shutils_eval_redirect_policy.h"' in source
    assert '#include "shutils_eval_wait_status_policy.h"' in source
    child = body(source, "_eval(char *const argv[]")
    compact = " ".join(child.split())
    assert "redirect_status = shutils_eval_redirect_with_ops(" in compact
    assert "if (redirect_status != 0)" in compact
    assert "_exit(redirect_status > 0 && redirect_status <= 255 ? redirect_status : EIO);" in compact
    assert compact.index("if (redirect_status != 0)") < compact.index("execvp(argv[0], argv)")
    assert "open(path, flags, 0644)" not in child and "dup2(fd," not in child
    compact_policy = " ".join((shared / "shutils_eval_redirect_policy.h").read_text().split())
    assert "return 65536L;" in compact_policy
    assert "for (fd = 3; fd < limit; ++fd)" in compact_policy
    assert "fd_limit = sysconf(_SC_OPEN_MAX);" in compact
    compact_child = "".join(child.split())
    assert "shutils_eval_close_unneeded_fds(fd_limit,shutils_eval_redirect_close,NULL);" in compact_child
    assert "int exec_error = errno > 0 ? errno : EIO;" in compact
    assert "_exit(shutils_eval_exec_exit_status(exec_error));" in compact
    assert "exit(errno);" not in compact
    assert "return shutils_eval_wait_status_result(status);" in compact
    wait_policy = " ".join((shared / "shutils_eval_wait_status_policy.h").read_text().split())
    assert "if (WIFEXITED(wait_status)) {" in wait_policy
    assert "errno = 0;" in wait_policy
    assert wait_policy.index("errno = 0;") < wait_policy.index(
        "return WEXITSTATUS(wait_status);"
    )
    assert "errno = EIO; return EIO;" in wait_policy
    wait_test = (shared / "tests/shutils_eval_wait_status_policy.c").read_text()
    for marker in (
        "test_normal_exit_codes_are_preserved",
        "errno = EBUSY;",
        "errno = EINTR;",
        "test_signal_termination_maps_to_errno",
        "WIFSIGNALED(wait_status)",
        "_eval child wait-status normalization regression: PASS",
    ):
        assert marker in wait_test, f"missing wait-status regression: {marker}"
    compact_policy = " ".join((shared / "shutils_eval_redirect_policy.h").read_text().split())
    assert "return exec_errno > 0 && exec_errno <= 255 ? exec_errno : EIO;" in compact_policy
    for marker in (
        "test_open_failure", "test_stdout_dup_failure", "test_stderr_dup_failure",
        "test_close_failure", "test_standard_fd_reuse", "test_invalid_targets",
        "_eval redirection, inherited-fd and exec-failure policy: PASS",
    ):
        assert marker in regression, f"missing regression case: {marker}"

    sync_policy = " ".join((shared / "shutils_sync_wait_policy.h").read_text().split())
    sync_test = (shared / "tests/shutils_sync_wait_policy.c").read_text()
    assert "shutils_sync_wait_cancel_child_with_ops(" in sync_policy
    assert "get_process_group(child_pid, context)" in sync_policy
    assert "if (process_group == child_pid)" in sync_policy
    assert "signal_target = -child_pid;" in sync_policy
    assert "signal_process(signal_target, SIGKILL, context)" in sync_policy
    assert "wait_child(child_pid, status, 0, context)" in sync_policy
    cancel_body = body(sync_policy, "shutils_sync_wait_cancel_child_with_ops(")
    assert "process_io_retry_interrupted(&interruptions)" in cancel_body
    assert "shutils_sync_wait_cancel_child_with_ops(" in compact
    assert "if (wait_error == EINTR)" in compact
    cleanup_branch = compact.index("if (wait_error == EINTR)")
    cleanup_call = compact.index("shutils_sync_wait_cancel_child_with_ops", cleanup_branch)
    restore_mask = compact.index(
        "mask_status = shutils_sync_wait_restore_mask(&old_mask, sigprocmask);",
        cleanup_branch,
    )
    assert cleanup_call < restore_mask
    assert "shutils_getpgid_call" in compact and "shutils_kill_call" in compact
    for marker in (
        "test_cancel_targets_private_group_and_reaps_exact_child",
        "test_cancel_targets_only_child_outside_private_group",
        "test_cancel_skips_signal_when_child_is_already_gone",
        "test_cancel_falls_back_to_exact_child_on_group_lookup_error",
        "test_cancel_retries_exact_reap_after_eintr",
        "test_cancel_wait_interruptions_are_bounded",
        "test_cancel_reports_signal_failure_without_waiting",
        "test_cancel_rejects_invalid_arguments",
        "test_cancel_private_group_with_real_child",
        "test_cancel_nonleader_with_real_child",
        "synchronous _eval wait cleanup regression: PASS",
    ):
        assert marker in sync_test, f"missing synchronous wait cleanup case: {marker}"

    print("_eval redirection fail-closed source contract: PASS")
except AssertionError as error:
    print(f"_eval redirection source contract: FAIL: {error}", file=sys.stderr)
    raise SystemExit(1)
