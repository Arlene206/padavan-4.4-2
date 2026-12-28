#!/usr/bin/env python3
"""Keep detached-daemon startup waits EINTR-aware in net.c."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net.c").read_text(encoding="utf-8")
WAIT_POLICY = (ROOT / "trunk/user/rc/src/service_wait_policy.h").read_text(
    encoding="utf-8"
)
WAIT_TEST = (ROOT / "trunk/user/rc/src/tests/service_wait_policy.c").read_text(
    encoding="utf-8"
)
WAN_SOURCE = (ROOT / "trunk/user/rc/src/net_wan.c").read_text(encoding="utf-8")


def function_body(source, signature):
    start = source.find(signature)
    assert start >= 0, "missing function: " + signature
    opening = source.find("{", start + len(signature))
    assert opening >= 0, "missing function body: " + signature
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


assert '#include "service_wait_policy.h"' in SOURCE
for signature in (
    "iptv_proxy_process_wait(void *context, unsigned int seconds)",
    "xupnpd_process_wait(void *context, unsigned int seconds)",
):
    body = function_body(SOURCE, signature)
    assert "return service_wait_seconds(seconds);" in body, signature
    assert "sleep(" not in body, signature
    assert "errno = EINTR" not in body, signature

assert "SERVICE_WAIT_MAX_INTERRUPTS" in WAIT_POLICY
assert "seconds = remaining;" in WAIT_POLICY
assert "test_sleep_eintr_retries_use_unslept_remainder" in WAIT_TEST
assert "test_repeated_sleep_eintr_is_bounded" in WAIT_TEST

wan_wait = function_body(WAN_SOURCE, "detect_wan_startup_wait(void *context, unsigned int seconds)")
assert "return service_wait_seconds(seconds);" in wan_wait
assert "sleep(" not in wan_wait
wan_ready = function_body(WAN_SOURCE, "detect_wan_wait_for_ready(void)")
assert "detect_wan_startup_wait" in wan_ready
assert "detached_daemon_start_postcondition_with_ops" in wan_ready
wan_start = function_body(WAN_SOURCE, "start_detect_wan_with_readiness(void)")
assert "startup_status = detect_wan_wait_for_ready();" in wan_start
assert "if (launch_status != 0)" in wan_start
print("IPTV proxy, xupnpd and detect_wan startup waits preserve EINTR remainders: PASS")
