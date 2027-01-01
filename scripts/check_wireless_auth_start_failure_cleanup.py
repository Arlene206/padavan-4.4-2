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
auth_allowed = compact(body(
    policy, "wireless_restart_auth_start_cleanup_authenticator_allowed("
))
assert "returnband_status==0;" in auth_allowed
assert "wireless_restart_rollback_status(band_status,authenticator_status)" in policy_status
assert "band_status!=0||authenticator_status!=0" in policy_gate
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
    band_stop = "auth_band_cleanup_status=wireless_restart_stop_band_with_retry("
    auth_gate = "if(wireless_restart_auth_start_cleanup_authenticator_allowed(auth_band_cleanup_status))"
    assert function.index(band_stop) < function.index(auth_gate), name
    assert function.index(auth_gate) < function.index(
        "auth_daemon_cleanup_status=stop_8021x_" + ("wl" if name.endswith("_wl(int radio_on, int need_reload_conf)") else "rt") + "();"
    ), name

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

for signature, peer_auth, own_auth, peer_band, own_band in (
    (
        "restart_wifi_wl(int radio_on, int need_reload_conf)",
        "auth_peer_cleanup_status=stop_8021x_rt();",
        "auth_daemon_cleanup_status=stop_8021x_wl();",
        "wireless_restart_stop_band_with_retry(0)",
        "wireless_restart_stop_band_with_retry(1)",
    ),
    (
        "restart_wifi_rt(int radio_on, int need_reload_conf)",
        "auth_peer_cleanup_status=stop_8021x_wl();",
        "auth_daemon_cleanup_status=stop_8021x_rt();",
        "wireless_restart_stop_band_with_retry(1)",
        "wireless_restart_stop_band_with_retry(0)",
    ),
):
    function = compact(body(source, signature))
    peer_band_pos = function.index("auth_band_cleanup_status=" + peer_band + ";")
    peer_auth_gate = function.index(
        "if(wireless_restart_auth_start_cleanup_authenticator_allowed(auth_band_cleanup_status))",
        peer_band_pos,
    )
    peer_auth_pos = function.index(peer_auth, peer_auth_gate)
    own_band_pos = function.index("peer_band_cleanup_status=" + own_band + ";", peer_auth_pos)
    own_auth_gate = function.index(
        "if(wireless_restart_auth_start_cleanup_authenticator_allowed(peer_band_cleanup_status))",
        own_band_pos,
    )
    own_auth_pos = function.index(own_auth, own_auth_gate)
    assert peer_band_pos < peer_auth_gate < peer_auth_pos < own_band_pos < own_auth_gate < own_auth_pos

# The DBDC peer-interface startup can fail after the primary authenticator is
# already active. Bring the primary band down before stopping that daemon too.
for signature, peer_start, peer_band, primary_band, primary_auth in (
    (
        "restart_wifi_wl(int radio_on, int need_reload_conf)",
        "start_status=start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(rt_radio_on,rt_mode_x,is_ap_mode,&startup_cleanup_status);",
        "wireless_restart_stop_band_with_retry(0)",
        "wireless_restart_stop_band_with_retry(1)",
        "auth_daemon_cleanup_status=stop_8021x_wl();",
    ),
    (
        "restart_wifi_rt(int radio_on, int need_reload_conf)",
        "start_status=start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(wl_radio_on,wl_mode_x,&startup_cleanup_status);",
        "wireless_restart_stop_band_with_retry(1)",
        "wireless_restart_stop_band_with_retry(0)",
        "auth_daemon_cleanup_status=stop_8021x_rt();",
    ),
):
    function = compact(body(source, signature))
    peer_start_pos = function.index(peer_start)
    peer_band_pos = function.index(
        "auth_band_cleanup_status=" + peer_band + ";", peer_start_pos
    )
    primary_band_pos = function.index(
        "peer_band_cleanup_status=" + primary_band + ";", peer_band_pos
    )
    auth_gate_pos = function.index(
        "if(wireless_restart_auth_start_cleanup_authenticator_allowed(peer_band_cleanup_status))",
        primary_band_pos,
    )
    auth_stop_pos = function.index(primary_auth, auth_gate_pos)
    fail_closed_pos = function.index(
        "wireless_restart_auth_start_failure_fail_closed(", auth_stop_pos
    )
    assert (
        peer_start_pos < peer_band_pos < primary_band_pos
        < auth_gate_pos < auth_stop_pos < fail_closed_pos
    ), signature
    assert "peer_band_cleanup_status!=0||auth_daemon_cleanup_status!=0" in function

print("Wireless 802.1X startup-failure daemon retry contract: PASS")
