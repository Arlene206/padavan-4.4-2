#!/usr/bin/env python3
"""Ensure UDPXY parent cleanup does not abandon waitpid on EINTR."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/udpxy/src/udpxy.c").read_text(encoding="utf-8")
policy = (ROOT / "trunk/user/udpxy/src/udpxy_waitpid_retry_policy.h").read_text(encoding="utf-8")
test = (ROOT / "trunk/user/udpxy/src/test/udpxy_waitpid_retry_policy.c").read_text(encoding="utf-8")


def function_body(text, signature):
    start = text.index(signature)
    opening = text.index("{", start)
    depth = 0
    state = "code"
    pos = opening
    while pos < len(text):
        ch = text[pos]
        nxt = text[pos + 1] if pos + 1 < len(text) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return text[opening + 1:pos]
        elif state in ("string", "char"):
            if ch == chr(92):
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "comment" and ch == "*" and nxt == "/":
            state = "code"
            pos += 1
        pos += 1
    raise AssertionError("unterminated function: " + signature)


cleanup = function_body(source, "wait_children( struct server_ctx* ctx, int options )")
adapter = function_body(source, "udpxy_waitpid_system(pid_t child_pid")
assert '#include "udpxy_waitpid_retry_policy.h"' in source
assert "udpxy_waitpid_with_retry(" in cleanup
assert "waitpid(" not in cleanup
assert "udpxy_waitpid_system, NULL" in cleanup
assert "return waitpid(child_pid, status, options);" in adapter
assert "if (result >= 0 || errno != EINTR)" in policy
assert "errno = EINVAL;" in policy
children_policy = (ROOT / "trunk/user/udpxy/src/udpxy_wait_children_policy.h").read_text(encoding="utf-8")
assert "udpxy_wait_children_skip_poll(g_childexit, options)" in cleanup
assert "test_nonblocking_poll_skips_only_without_a_pending_sigchld" in test
assert "!child_exit_pending && (options & WNOHANG)" in children_policy
for marker in (
    "test_eintr_is_retried_until_a_child_is_reaped",
    "test_wnohang_no_child_result_is_returned_without_retry",
    "test_non_eintr_failure_is_returned_immediately",
    "test_invalid_arguments_fail_closed",
):
    assert marker in test, marker
print("UDPXY child-reaping waitpid EINTR source contract: PASS")
