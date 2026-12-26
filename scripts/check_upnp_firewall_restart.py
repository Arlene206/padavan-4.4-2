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

assert "miniupnpd_firewall_restart_preflight_status" in policy
assert "PROCESS_PRESENCE_ABSENT" in policy
assert "PROCESS_PRESENCE_RUNNING" in policy
assert "PROCESS_PRESENCE_UNKNOWN" in policy
assert "scan_error > 0 ? scan_error : EIO" in policy
assert "PROCESS_PRESENCE_UNKNOWN, EACCES" in tests
assert "(enum process_presence)9" in tests

print("MiniUPnP firewall restart preflight, lifecycle lock and refresh ordering: PASS")
