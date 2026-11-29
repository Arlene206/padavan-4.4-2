#!/usr/bin/env python3
"""Guard bounded SIGCHLD wait retries and deferred reaper recovery."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
base = ROOT / "trunk/user/uqmi/libubox"
source = (base / "uloop.c").read_text()
policy = (base / "uloop_process_wait_policy.h").read_text()
test = (base / "tests/uloop_process_wait_policy.c").read_text()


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
    assert '#include "uloop_process_wait_policy.h"' in source
    reaper = body(source, "static void uloop_handle_processes(void)")
    adapter = body(source, "uloop_process_waitpid_call(pid_t child,")
    retry_cb = body(source, "uloop_sigchld_retry_cb(struct uloop_timeout *timeout)")
    assert "uloop_process_waitpid_with_retry(-1, &ret, WNOHANG" in reaper
    assert "waitpid(" not in reaper
    assert "uloop_timeout_cancel(&uloop_sigchld_retry)" in reaper
    assert "if (retry_exhausted)" in reaper
    assert "uloop_timeout_set(&uloop_sigchld_retry, 1000)" in reaper
    assert "return waitpid(child, status, options, context);" not in adapter
    assert "return waitpid(child, status, options, context);" not in source
    assert "return waitpid(child, status, options);" in adapter
    assert "do_sigchld = true;" in retry_cb
    assert "ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES 8U" in policy
    assert "interruptions >= ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES" in policy
    for marker in ("test_retries_through_budget_then_returns_child",
                   "test_exhaustion_is_reported_after_bounded_calls",
                   "test_non_eintr_error_is_not_retried",
                   "test_no_ready_child_is_preserved",
                   "test_missing_callback_is_rejected"):
        assert marker in test, "missing regression: " + marker
    print("uloop SIGCHLD deferred-reap source contract: PASS")
except AssertionError as exc:
    print("uloop process-reap source contract: FAIL: " + str(exc), file=sys.stderr)
    raise SystemExit(1)
