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

snapshot = body(policy, "detect_internet_read_probe_settings(")
snapshot_compact = "".join(snapshot.split())
mode_read = snapshot_compact.index("get_value(context,ap_mode_key,&ap_mode_text)")
mode_decode = snapshot_compact.index(
    "rc_ap_mode_read_status(ap_mode_read_result,ap_mode_read_errno,ap_mode_text,ap_mode)"
)
transaction_end = snapshot_compact.index("api_result=end_transaction(context);")
assert mode_read < mode_decode < transaction_end
settings = body(detect, "di_load_settings(void)")
settings_compact = "".join(settings.split())
assert '"wan_route_x"' in settings
assert "&poll_mode,&ap_mode" in settings_compact
assert "get_ap_mode_status(" not in settings
for marker in (
    "test_probe_settings_share_one_generation_across_all_hosts_poll_mode_and_ap_mode",
    "test_probe_snapshot_ap_mode_failure_closes_and_invalidates_all_hosts",
    "test_probe_snapshot_missing_ap_mode_preserves_router_default",
):
    assert marker in test and marker + "();" in test
assert workflow.count("scripts/check_detect_internet_connect_eintr.py") == 3
assert "Check interrupted nonblocking connect retries use fresh sockets" in workflow

print("detect_internet interrupted connect recovery contract: PASS")
