#!/usr/bin/env python3
"""Guard the interrupted nonblocking connect() recovery path."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
detect = (RC / "detect_internet.c").read_text(encoding="utf-8")
policy = (RC / "detect_internet_host_policy.h").read_text(encoding="utf-8")
test = (RC / "tests/detect_internet_host_policy.c").read_text(encoding="utf-8")
workflow = (ROOT / ".github/workflows/detect-internet-signal-stability.yml").read_text(
    encoding="utf-8"
)


def body(source, signature):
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
    raise AssertionError("unterminated function: " + signature)


connect = body(
    detect, "di_connect_to_host(const struct sockaddr_in *p_sa_dst, int timeout)"
)
compact = "".join(connect.split())
connect_call = compact.index(
    "ret=connect(fd,(structsockaddr*)p_sa_dst,sizeof(structsockaddr_in));"
)
retry = compact.index("detect_internet_connect_retry_fresh_socket(", connect_call)
retry_close = compact.index("(void)close(fd);", retry)
retry_count = compact.index("++connect_interruptions;", retry_close)
retry_goto = compact.index("gotoretry_connect;", retry_count)
failure_gate = compact.index("if(ret<0&&errno!=EINPROGRESS)", retry_goto)

assert "retry_connect:" in connect
assert connect.index("retry_connect:") < connect.index("fd = socket(")
assert connect_call < retry < retry_close < retry_count < retry_goto < failure_gate
assert "connect_interruptions = 0U;" in connect
assert "DETECT_INTERNET_CONNECT_MAX_EINTR_RETRIES 8U" in policy
assert "interruptions < DETECT_INTERNET_CONNECT_MAX_EINTR_RETRIES" in policy
assert "connect_status < 0 && connect_errno == EINTR" in policy
assert "!pause_received" in policy
assert "test_connect_eintr_restarts_on_fresh_socket_with_budget" in test
assert "test_connect_eintr_restarts_on_fresh_socket_with_budget();" in test
assert workflow.count("scripts/check_detect_internet_connect_eintr.py") == 3
assert "Check interrupted nonblocking connect retries use fresh sockets" in workflow

print("detect_internet interrupted connect recovery contract: PASS")
