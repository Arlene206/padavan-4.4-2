#!/usr/bin/env python3
"""Verify DBDC peer restore has a real final authenticator/radio fail-closed pass."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
source = (RC / "net_wifi.c").read_text()
policy = (RC / "wireless_restart_policy.h").read_text()
tests = (RC / "tests/wireless_restart_policy.c").read_text()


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


fail_closed = compact(body(
    source, "wireless_restart_peer_fail_closed(void *opaque, int status)"
))
runner = compact(body(policy, "wireless_restart_peer_fail_closed_run("))
assert "wireless_restart_peer_fail_closed_run(" in fail_closed
assert "context->failure_status=status;" in fail_closed
assert "wireless_guest_restart_fail_closed_with_context(" not in fail_closed

callbacks = (
    (
        "wireless_restart_peer_fail_closed_stop_authenticator(void *opaque)",
        "context->is_5g?stop_8021x_wl():stop_8021x_rt()",
    ),
    (
        "wireless_restart_peer_fail_closed_stop_interfaces(void *opaque)",
        "wireless_restart_stop_band_with_retry(context->is_5g)",
    ),
    (
        "wireless_restart_peer_fail_closed_guest_isolation(void *opaque)",
        "wireless_guest_restart_fail_closed_with_context(",
    ),
)
callback_bodies = []
for signature, expected in callbacks:
    callback = compact(body(source, signature))
    assert compact(expected) in callback, signature
    callback_bodies.append(callback)

interface_stop = "*interface_status=operations->stop_interfaces(context);"
authenticator_stop = "*authenticator_status=operations->stop_authenticator(context);"
guest_reconcile = "*guest_isolation_status=operations->reconcile_guest_isolation(context);"
assert runner.index(interface_stop) < runner.index(authenticator_stop)
assert runner.index(authenticator_stop) < runner.index(guest_reconcile)
assert "if(*interface_status==0)*authenticator_status=operations->stop_authenticator(context);" in runner
assert "else*authenticator_status=-ECANCELED;" in runner
assert "wireless_restart_rollback_status(*interface_status,*authenticator_status)" in runner
assert "wireless_restart_rollback_status(" in runner
assert "test_dbdc_peer_fail_closed_retries_every_cleanup_stage" in tests
assert "test_dbdc_peer_fail_closed_retries_every_cleanup_stage()" in tests
assert all("return-EINVAL;" in callback for callback in callback_bodies)

print("DBDC peer final authenticator/radio fail-closed cleanup contract: PASS")
