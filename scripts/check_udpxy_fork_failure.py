#!/usr/bin/env python3
"""Guard UDPXY client creation against treating fork() failure as the parent."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/udpxy/src/udpxy.c").read_text(encoding="utf-8")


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
            elif ch == "{" :
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return text[opening + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\\\":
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


body = function_body(source, "udp_relay( int sockfd, struct server_ctx* ctx )")
fork_pos = body.index("new_pid = fork();")
classify = "udpxy_client_fork_classify(new_pid, errno)"
classify_pos = body.index(classify)
error_branch = "if (UDPXY_CLIENT_FORK_FAILED == fork_action)"
error_pos = body.index(error_branch)
parent_branch = "if (UDPXY_CLIENT_FORK_PARENT == fork_action)"
parent_pos = body.index(parent_branch)
add_client = body.index("add_client( ctx, new_pid, mcast_addr, port, sockfd )")
child_path = body.index("/* child process:")
assert fork_pos < classify_pos < error_pos < parent_pos < add_client < child_path
failure = body[error_pos:parent_pos]
for required in (
    "fork_errno = errno;",
    'mperror(g_flog, fork_errno, "%s: fork", __func__);',
    'send_http_response(sockfd, 503, "Service Unavailable")',
    "errno = fork_errno;",
    "return ERR_INTERNAL;",
):
    assert required in failure, required
assert "0 != (new_pid = fork())" not in body
registration_failure = body[add_client:child_path]
assert "if (0 != rc)" in registration_failure
assert "fork_errno = errno;" in registration_failure
assert "udpxy_client_abort_unregistered(new_pid, rc, kill)" in registration_failure
assert "errno = fork_errno;" in registration_failure
assert "terminate unregistered client" in registration_failure
print("UDPXY fork failure and client registration source contract: PASS")
