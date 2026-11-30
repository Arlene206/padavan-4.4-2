#!/usr/bin/env python3
"""Guard fail-closed validation of the external PAP prompter child."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
base = ROOT / "trunk/user/pppd/ppp-2.4.7/pppd"
source = (base / "plugins/passprompt.c").read_text()
policy = (base / "pppd_passprompt_exit_policy.h").read_text()
wait_policy = (base / "pppd_wait_retry_policy.h").read_text()
io_policy = (base / "pppd_passprompt_io_policy.h").read_text()
test = (base / "tests/pppd_passprompt_exit_policy.c").read_text()
io_test = (base / "tests/pppd_passprompt_io_policy.c").read_text()

def body(text: str, marker: str) -> str:
    start = text.find(marker)
    if start < 0:
        raise AssertionError("missing function: " + marker)
    brace = text.find("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + marker)

try:
    assert '#include "pppd_passprompt_exit_policy.h"' in source
    assert '#include "../pppd_wait_retry_policy.h"' in source
    assert '#include "../pppd_passprompt_io_policy.h"' in source
    prompt = body(source, "static int promptpass(char *user, char *passwd)")
    assert "pppd_passprompt_read_with_retry(" in prompt
    assert "read(p[0]" not in prompt
    assert "if (errno == EINTR)" not in prompt
    assert "pppd_waitpid_with_retry(kid, &wstat, 0" in prompt
    assert "waitpid(kid" not in prompt
    assert "PPPD_WAIT_MAX_EINTR_RETRIES 8U" in wait_policy
    assert "PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES 8U" in io_policy
    assert "interruptions >= PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES" in io_policy
    assert "if (wait_result != kid)" in prompt
    assert "pppd_passprompt_exit_succeeded(1, wstat)" in prompt
    assert "WEXITSTATUS(status)" not in prompt
    assert "WEXITSTATUS(wait_status) == 0" in policy
    assert "!WIFEXITED(wait_status)" in policy
    for marker in ("test_successful_child_exit",
                   "test_nonzero_child_exit_fails_closed",
                   "test_signalled_child_fails_closed",
                   "test_failed_wait_fails_closed_even_with_zero_status"):
        assert marker in test, "missing regression: " + marker
    for marker in ("test_read_retries_through_budget_then_returns_data",
                   "test_read_exhaustion_is_bounded_and_fails",
                   "test_non_interrupt_error_is_not_retried",
                   "test_eof_is_returned_without_retry",
                   "test_missing_callback_is_rejected",
                   "test_missing_buffer_is_rejected_before_read"):
        assert marker in io_test, "missing read regression: " + marker
    print("PPPD passprompt fail-closed child-status source contract: PASS")
except AssertionError as exc:
    print("PPPD passprompt source contract: FAIL: " + str(exc), file=sys.stderr)
    raise SystemExit(1)
