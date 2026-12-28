#!/usr/bin/env python3
"""Ensure failed 802.1X launches retry daemon cleanup after radio teardown."""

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


rollback = compact(body(
    source, "wireless_restart_auth_start_failure_fail_closed(int is_5g,"
))
assert "wireless_restart_stop_failure_fail_closed(&context,status);" in rollback

policy_status = compact(body(
    policy, "wireless_restart_auth_start_cleanup_status("
))
policy_gate = compact(body(
    policy, "wireless_restart_auth_start_cleanup_requires_fail_closed("
))
assert "wireless_restart_rollback_status(authenticator_status,band_status)" in policy_status
assert "authenticator_status!=0||band_status!=0" in policy_gate
assert "test_auth_start_failure_cleanup_retries_orphaned_daemon" in tests
assert "test_auth_start_failure_cleanup_retries_orphaned_daemon()" in tests

for name, primary_band, cleanup_var in (
    ("restart_wifi_wl(int radio_on, int need_reload_conf)", "1", "auth_daemon_cleanup_status"),
    ("restart_wifi_rt(int radio_on, int need_reload_conf)", "0", "auth_daemon_cleanup_status"),
):
    function = compact(body(source, name))
    assert function.count("wireless_restart_auth_start_failure_fail_closed(") >= 1, name
    assert "wireless_restart_auth_start_cleanup_requires_fail_closed(" in function, name
    assert cleanup_var in function, name

assert "auth_peer_cleanup_status!=0||auth_band_cleanup_status!=0" in compact(
    body(source, "restart_wifi_wl(int radio_on, int need_reload_conf)")
)
assert "auth_daemon_cleanup_status!=0||peer_band_cleanup_status!=0" in compact(
    body(source, "restart_wifi_wl(int radio_on, int need_reload_conf)")
)
assert "auth_peer_cleanup_status!=0||auth_band_cleanup_status!=0" in compact(
    body(source, "restart_wifi_rt(int radio_on, int need_reload_conf)")
)
assert "auth_daemon_cleanup_status!=0||peer_band_cleanup_status!=0" in compact(
    body(source, "restart_wifi_rt(int radio_on, int need_reload_conf)")
)

print("Wireless 802.1X startup-failure daemon retry contract: PASS")
