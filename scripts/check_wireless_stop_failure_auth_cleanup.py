#!/usr/bin/env python3
"""Check that wireless stop-failure rollback stops 802.1X only after VIF teardown."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
source = (SRC / "net_wifi.c").read_text()
policy = (SRC / "wireless_restart_policy.h").read_text()
tests = (SRC / "tests/wireless_restart_policy.c").read_text()


def body(text: str, signature: str) -> str:
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


def compact(text: str) -> str:
    return "".join(text.split())


def compound_body(text: str, token: str) -> str:
    start = text.index(token)
    opening = text.index("{", start)
    depth = 0
    for pos in range(opening, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:pos]
    raise AssertionError("unterminated compound body: " + token)


runner = compact(body(policy, "wireless_restart_restore_after_stop_failure("))
stop_band = "*cleanup_status=operations->stop_band(context);"
stop_auth = "*cleanup_status=operations->stop_authenticator(context);"
assert runner.index(stop_band) < runner.index(stop_auth)
assert runner.index("if(*cleanup_status!=0)") < runner.index(stop_auth)
assert "operations->fail_closed(context,*cleanup_status);" in runner

stop_auth_callback = compact(body(
    source, "wireless_restart_stop_failure_stop_authenticator(void *opaque)"
))
assert "context->is_5g?stop_8021x_wl():stop_8021x_rt()" in stop_auth_callback

fail_closed = compact(body(
    source, "wireless_restart_stop_failure_fail_closed(void *opaque, int status)"
))
retry = "retry_status=context->is_5g?stop_wifi_all_wl():stop_wifi_all_rt();"
assert retry in fail_closed
assert fail_closed.index(retry) < fail_closed.index("if(retry_status==0)")
assert "auth_status=context->is_5g?stop_8021x_wl():stop_8021x_rt()" in fail_closed
assert fail_closed.index("if(retry_status==0)") < fail_closed.index(
    "auth_status=context->is_5g?stop_8021x_wl():stop_8021x_rt()"
)
assert fail_closed.index("wireless_guest_restart_fail_closed_with_context(") > (
    fail_closed.index("if(retry_status==0)")
)
assert "test_partial_stop_restore_failure_restarts_full_shutdown" in tests
assert "WIRELESS_RESTORE_FAILURE_STOP_AUTHENTICATOR" in tests
assert "test_partial_stop_restore_failure_restarts_full_shutdown()" in tests


# WAN reconciliation may change errno. Preserve the original authenticator-stop
# error across logging, band recovery and AP-client WAN follow-up.
for signature, stop_calls in (
    (
        "restart_wifi_wl(int radio_on, int need_reload_conf)",
        ("stop_status = stop_8021x_wl();", "stop_status = stop_8021x_rt();"),
    ),
    (
        "restart_wifi_rt(int radio_on, int need_reload_conf)",
        ("stop_status = stop_8021x_rt();", "stop_status = stop_8021x_wl();"),
    ),
):
    restart = body(source, signature)
    assert "int stop_status, rollback_status, stop_failure_errno;" in restart
    for stop_call in stop_calls:
        call_pos = restart.index(stop_call)
        failure_at = restart.index("if (stop_status != 0)", call_pos)
        failure = compact(compound_body(
            restart[failure_at:], "if (stop_status != 0)"
        ))
        capture = (
            "stop_failure_errno=wireless_restart_failure_errno(stop_status,errno);"
        )
        restore = "rc_service_lifecycle_restore_errno(stop_failure_errno);"
        assert failure.startswith(capture), (signature, stop_call)
        assert (
            failure.index("wireless_restart_reconcile_apcli_wan(")
            < failure.index(restore)
            < failure.index("returnstop_status;")
        ), (signature, stop_call)

assert "test_stop_failure_errno_is_normalized_before_recovery" in tests
assert "test_stop_failure_errno_is_normalized_before_recovery()" in tests

print("Wireless stop-failure authenticator teardown ordering: PASS")
