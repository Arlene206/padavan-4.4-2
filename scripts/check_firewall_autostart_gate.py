#!/usr/bin/env python3
"""Keep privileged boot scripts behind the same firewall authorization as listeners."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = (ROOT / "trunk/user/rc/src/rc.c").read_text()
AUTOSTART = (
    ROOT / "trunk/user/scripts/files/usr/bin/autostart.sh"
).read_text()


def block_body(source: str, opening_brace: int) -> str:
    depth = 0
    state = "code"
    escaped = False
    pos = opening_brace
    while pos < len(source):
        char = source[pos]
        following = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and following == "/":
                state = "code"
                pos += 1
        elif state in ("string", "character"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (
                state == "character" and char == "'"
            ):
                state = "code"
        elif char == "/" and following == "/":
            state = "line"
            pos += 1
        elif char == "/" and following == "*":
            state = "block"
            pos += 1
        elif char == '"':
            state = "string"
        elif char == "'":
            state = "character"
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[opening_brace + 1 : pos]
        pos += 1
    raise AssertionError("unterminated C block")


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    return block_body(source, opening)


router = function_body(RC, "init_router(void)")
assert "firewall_startup_policy_protected_listeners_boot_allowed_checked(" in RC

assignment = "boot_scripts_start_allowed ="
assignment_at = router.index(assignment)
assignment_end = router.index(";", assignment_at)
assignment_text = router[assignment_at:assignment_end]
for required in (
    "firewall_startup_policy_protected_listeners_boot_allowed_checked(",
    "ap_mode_status",
    "is_ap_mode",
    "firewall_startup_status",
):
    assert required in assignment_text

assert router.index("services_set_protected_listeners_boot_policy(") < assignment_at
copy_scripts_at = router.index('system("/usr/bin/copyscripts.sh")')
assert assignment_at < copy_scripts_at < router.index("if (boot_scripts_start_allowed)")

gate_at = router.index("if (boot_scripts_start_allowed)")
gate_opening = router.index("{", gate_at)
gate_body = block_body(router, gate_opening)
started_script_call = 'start_detached_script("/etc/storage/started_script.sh", NULL)'
autostart_call = 'start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0")'
assert started_script_call in gate_body
assert autostart_call in gate_body
assert router.count(started_script_call) == 1
assert router.count(autostart_call) == 1

gate_close = gate_opening + 1 + len(gate_body)
trailing = router[gate_close + 1 :].lstrip()
assert trailing.startswith("else")
else_opening = trailing.index("{")
else_body = block_body(trailing, else_opening)
assert "Skipping persistent user startup and optional-service autostart scripts" in else_body

# The WireGuard launcher is distinct from ordinary protected listeners: it
# also requires PID 1's checked WAN authorization. The launcher argument is
# explicit and the script defaults absent/malformed values to deny.
assert "vpn_server_start_allowed = firewall_startup_policy_vpn_boot_allowed(" in router
autostart_launch = 'start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0")'
assert autostart_launch in router
assert "char *argv[] = { (char *)script_path, (char *)script_argument, NULL };" in RC
assert 'start_detached_script("/etc/storage/started_script.sh", NULL)' in router
assert 'remote_services_boot_allowed=0' in AUTOSTART
assert 'case "${1:-}" in\n\t1) remote_services_boot_allowed=1 ;;\nesac' in AUTOSTART
wireguard_gate = AUTOSTART.index('if [ "$remote_services_boot_allowed" = "1" ]; then')
wireguard_start = AUTOSTART.index('/usr/bin/wireguard.sh start')
assert wireguard_gate < wireguard_start
assert 'Skipping WireGuard autostart: remote firewall/WAN authorization was not granted' in AUTOSTART
assert AUTOSTART.count('/usr/bin/wireguard.sh start') == 1

for marker in (
    "/etc/storage/ap_script.sh >/dev/null 2>&1 &",
    "/usr/bin/adguardhome.sh start",
    "/usr/bin/shadowsocks.sh start",
    "/usr/bin/wireguard.sh start",
):
    assert marker in AUTOSTART

print("PID 1 persistent and optional startup scripts require verified firewall/mode authorization: PASS")

# Runtime listener revocation must expose errno-style positive stop statuses
# when a stop callback returns one without modifying the cleared errno.
firewall_startup_policy_source = (
    Path(__file__).resolve().parents[1]
    / "trunk/user/rc/src/firewall_startup_policy.h"
).read_text(encoding="utf-8")
firewall_startup_test_source = (
    Path(__file__).resolve().parents[1]
    / "trunk/user/rc/src/tests/firewall_startup_policy.c"
).read_text(encoding="utf-8")
assert (
    "first_errno = first_status > 0 ? first_status : EIO;"
    in firewall_startup_policy_source
), "runtime listener stop policy must preserve positive errno-style statuses"
assert (
    "errno = EBUSY;" in firewall_startup_test_source
    and "assert(errno == EIO);" in firewall_startup_test_source
), "runtime listener positive-status errno regression is missing"
