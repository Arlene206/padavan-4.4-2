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

peer_restore = compact(body(policy, "wireless_restart_peer_restore_run("))
auth_start_failure = peer_restore.index("if(*auth_start_status!=0)")
restore_interface_stop = "*interface_cleanup_status=operations->stop_interfaces(context);"
restore_authenticator_stop = "*auth_cleanup_status=operations->stop_authenticator(context);"
interface_stop_pos = peer_restore.index(restore_interface_stop, auth_start_failure)
authenticator_stop_pos = peer_restore.index(restore_authenticator_stop, interface_stop_pos)
assert auth_start_failure < interface_stop_pos < authenticator_stop_pos
assert "if(*interface_cleanup_status==0)*auth_cleanup_status=operations->stop_authenticator(context);" in peer_restore
assert "else*auth_cleanup_status=-ECANCELED;" in peer_restore
assert "if(*interface_cleanup_status!=0)operations->fail_closed(context,*interface_cleanup_status);" in peer_restore
assert "elseif(*auth_cleanup_status!=0)operations->fail_closed(context,*auth_cleanup_status);" in peer_restore
assert peer_restore.index("wireless_restart_rollback_status(status,*interface_cleanup_status)") < (
    peer_restore.index("wireless_restart_rollback_status(status,*auth_cleanup_status)")
)
peer_restore_test = compact(body(
    tests, "test_dbdc_peer_restore_runs_auth_and_preserves_restore_error(void)"
))
assert "auth_cleanup_status!=-ECANCELED" in peer_restore_test
restore_failure_case = peer_restore_test[
    peer_restore_test.index("auth_start_status=-EIO;"):
]
assert restore_failure_case.index("events[2]!=WIRELESS_PEER_STOP_INTERFACES") < (
    restore_failure_case.index("events[3]!=WIRELESS_PEER_STOP_AUTH")
)

print("DBDC peer final authenticator/radio fail-closed cleanup contract: PASS")
