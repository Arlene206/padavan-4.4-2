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
    compact_policy = " ".join((shared / "shutils_eval_redirect_policy.h").read_text().split())
    assert "return exec_errno > 0 && exec_errno <= 255 ? exec_errno : EIO;" in compact_policy
    for marker in (
        "test_open_failure", "test_stdout_dup_failure", "test_stderr_dup_failure",
        "test_close_failure", "test_standard_fd_reuse", "test_invalid_targets",
        "_eval redirection, inherited-fd and exec-failure policy: PASS",
    ):
        assert marker in regression, f"missing regression case: {marker}"
    print("_eval redirection fail-closed source contract: PASS")
except AssertionError as error:
    print(f"_eval redirection source contract: FAIL: {error}", file=sys.stderr)
    raise SystemExit(1)
