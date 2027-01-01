#!/usr/bin/env python3
"""Check firewall table rebuild ordering against MiniUPnP process uncertainty."""
from pathlib import Path


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    pos = opening
    while pos < len(source):
        char = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                pos += 2
                continue
            if char == "/" and nxt == "/":
                state = "line"
                pos += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:pos]
        elif state == "quote":
            if char == chr(92):
                pos += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            pos += 2
            continue
        pos += 1
    raise AssertionError("unterminated function: " + signature)


net = Path("trunk/user/rc/src/net.c").read_text()
services = Path("trunk/user/rc/src/services_ex.c").read_text()
header = Path("trunk/user/rc/src/rc.h").read_text()
policy = Path("trunk/user/rc/src/miniupnpd_firewall_restart_policy.h").read_text()
tests = Path("trunk/user/rc/src/tests/upnp_restart_policy.c").read_text()

restart = function_body(net, "restart_firewall(void)")
guarded = function_body(
    services, "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)"
)

assert "restart_firewall_with_upnp_lifecycle_lock()" in restart
assert "update_upnp(" not in restart
assert "update_upnp_no_start(" not in restart
assert "int restart_firewall_with_upnp_lifecycle_lock(void);" in header

lock = guarded.index("miniupnpd_lifecycle_lock_acquire()")
scan = guarded.index("miniupnpd_process_presence(&scan_error)")
preflight = guarded.index("miniupnpd_firewall_restart_preflight_status(")
restore = guarded.index("restart_firewall_rules(&router_mode)")
refresh = guarded.index("update_upnp_locked(")
release = guarded.rindex("miniupnpd_lifecycle_lock_finish(")
assert lock < scan < preflight < restore < refresh < release
assert "if (preflight_status != 0)" in guarded
assert "if (firewall_rules_status_out)" in guarded
assert "*firewall_rules_status_out = preflight_status;" in guarded
assert "*firewall_rules_status_out = firewall_status;" in guarded
assert "preserving existing UPnP mappings" in guarded
assert "update_upnp_with_start_policy(" not in guarded

compact_guarded = "".join(guarded.split())
assert "services_set_upnp_runtime_start_allowed(router_mode==1&&firewall_status==0);" in compact_guarded
locked_restart = function_body(services, "restart_firewall_locked(void)")
assert "services_set_upnp_runtime_start_allowed(" in locked_restart

assert "miniupnpd_firewall_restart_preflight_status" in policy
assert "PROCESS_PRESENCE_ABSENT" in policy
assert "PROCESS_PRESENCE_RUNNING" in policy
assert "PROCESS_PRESENCE_UNKNOWN" in policy
assert "scan_error > 0 ? scan_error : EIO" in policy
assert "PROCESS_PRESENCE_UNKNOWN, EACCES" in tests
assert "(enum process_presence)9" in tests

runtime_services = Path("trunk/user/rc/src/services.c").read_text()
runtime_refresh = function_body(
    runtime_services,
    "services_refresh_protected_listeners_runtime_policy(int mode_read_status,"
)
runtime_auth = function_body(
    runtime_services,
    "services_upnp_start_authorization_status(void)"
)
compact_refresh = "".join(runtime_refresh.split())
compact_auth = "".join(runtime_auth.split())
assert (
    "miniupnpd_runtime_firewall_authorization_status(upnp_boot_start_allowed,checked_mode_read_status,checked_is_ap_mode,firewall_status)"
    in compact_refresh
)
assert "firewall_startup_policy_ap_mode_selector_status(mode_read_status,is_ap_mode)" in compact_refresh
assert "services_set_upnp_runtime_start_allowed(allow_upnp);" in compact_refresh
assert "if(!allow_upnp){errno=0;upnp_stop_status=stop_upnp();" in compact_refresh
assert "upnp_stop_status" in compact_refresh
assert "get_ap_mode_status(&is_ap_mode)" in compact_auth
assert (
    "miniupnpd_runtime_start_authorization_status(upnp_boot_start_allowed,upnp_runtime_start_allowed,mode_status,is_ap_mode)"
    in compact_auth
)
assert "services_set_upnp_runtime_start_allowed(int allow_upnp_start)" in runtime_services
assert "test_runtime_mode_authorization_fails_closed" in tests
assert "miniupnpd_runtime_mode_authorization_status" in policy

print("MiniUPnP firewall restart, runtime mode revocation and live start authorization: PASS")
