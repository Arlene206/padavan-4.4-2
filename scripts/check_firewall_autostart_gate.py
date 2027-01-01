#!/usr/bin/env python3
"""Keep privileged boot scripts behind the same firewall authorization as listeners."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = (ROOT / "trunk/user/rc/src/rc.c").read_text()
AUTOSTART = (
    ROOT / "trunk/user/scripts/files/usr/bin/autostart.sh"
).read_text()
RC_MAKEFILE = (ROOT / "trunk/user/rc/Makefile").read_text()
SERVICES = (ROOT / "trunk/user/rc/src/services.c").read_text()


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
wireguard_start = AUTOSTART.index(
    'run_optional_protected_listener_start "WireGuard" "wireguard"'
)
assert wireguard_gate < wireguard_start
assert 'Skipping WireGuard autostart: remote firewall/WAN authorization was not granted' in AUTOSTART
assert '/usr/bin/wireguard.sh start' not in AUTOSTART

# Delayed launchers must enqueue to PID 1. Its restart handlers re-read current
# listener policy and acquire the existing service lifecycle locks.
protected_listener_routes = {
    "adbyby": ("Adbyby", "RCN_RESTART_ADBYBY", "restart_adbyby"),
    "adguardhome": ("AdGuardHome", "RCN_RESTART_ADGUARDHOME", "restart_adguardhome"),
    "shadowsocks": ("Shadowsocks", "RCN_RESTART_SHADOWSOCKS", "restart_ss"),
    "smartdns": ("SmartDNS", "RCN_RESTART_SMARTDNS", "restart_smartdns"),
    "aldriver": ("AliyunDrive WebDAV", "RCN_RESTART_ALDRIVER", "restart_aldriver"),
    "wireguard": ("WireGuard", "RCN_RESTART_WIREGUARD", "restart_wireguard"),
}
notifier = function_body(RC, "notify_protected_listener_main(int argc, char **argv)")
assert "argc != 2" in notifier and "argv[1] == NULL" in notifier
assert "argv[1][0] == '\\0'" in notifier
protected_helper_at = AUTOSTART.index("run_optional_protected_listener_start()")
first_listener_gate_at = AUTOSTART.index(
    "if autostart_nvram_enabled adbyby_enable; then"
)
assert protected_helper_at < first_listener_gate_at, (
    "protected-listener dispatcher must be defined outside feature-specific NVRAM gates"
)
autostart_lines = [line.strip() for line in AUTOSTART.splitlines()]
for service, (label, event, handler) in protected_listener_routes.items():
    call = f'run_optional_protected_listener_start "{label}" "{service}"'
    assert autostart_lines.count(call) == 1, (
        f"{label} must have one top-level PID-1 launch call"
    )
    assert f'run_optional_start "{label}" {call}' not in AUTOSTART, (
        f"{label} must call the protected helper directly"
    )
    script_start = {
        "adbyby": "/usr/bin/adbyby.sh start",
        "adguardhome": "/usr/bin/adguardhome.sh start",
        "shadowsocks": "/usr/bin/shadowsocks.sh start",
        "smartdns": "/usr/bin/smartdns.sh start",
        "aldriver": "/usr/bin/aliyundrive-webdav.sh start",
        "wireguard": "/usr/bin/wireguard.sh start",
    }[service]
    assert script_start not in AUTOSTART, f"{label} must not bypass PID 1"
    assert f'if (strcmp(argv[1], "{service}") == 0)' in notifier
    assert f"notify_rc_status({event})" in notifier
    assert f"strcmp(entry->d_name, {event})" in RC
    event_at = RC.index(f"strcmp(entry->d_name, {event})")
    assert f"{handler}()" in RC[event_at : event_at + 300]
    assert (
        f'services_protected_listener_start_status("{label}")' in SERVICES
        or (service == "adbyby" and "adbyby_start_authorization_status()" in SERVICES)
        or (service == "wireguard" and "wireguard_start_authorization_status()" in SERVICES)
    )

assert 'if (!strcmp(base, "notify_protected_listener"))' in RC
assert "notify_protected_listener_main(argc, argv)" in RC
assert '$(LN) rc $(ROMFSDIR)/sbin/notify_protected_listener' in RC_MAKEFILE
protected_helper = function_body(AUTOSTART, "run_optional_protected_listener_start()")
assert '/sbin/notify_protected_listener "$_autostart_service"' in protected_helper
assert "start request rejected" in protected_helper

# AliDDNS, DDNSTO and ZeroTier are outbound clients, not these listener gates.
# FRP already has its dedicated PID-1 notify_frp alias.
for marker in (
    "/etc/storage/ap_script.sh >/dev/null 2>&1 &",
    "/usr/bin/aliddns.sh start",
    "/usr/bin/ddnsto.sh start",
    "/usr/bin/zerotier.sh start",
    "/sbin/notify_frp",
):
    assert marker in AUTOSTART

assert "return EINVAL;" in notifier, "unknown service names must fail closed"

print("PID 1 persistent and optional startup scripts require verified firewall/mode authorization: PASS")

# Runtime listener revocation must normalize each callback convention before
# preserving the first errno, including positive statuses, negative errno
# returns, and INT_MIN without invoking undefined signed negation.
firewall_startup_policy_source = (
    Path(__file__).resolve().parents[1]
    / "trunk/user/rc/src/firewall_startup_policy.h"
).read_text(encoding="utf-8")
firewall_startup_test_source = (
    Path(__file__).resolve().parents[1]
    / "trunk/user/rc/src/tests/firewall_startup_policy.c"
).read_text(encoding="utf-8")
stop_errno = function_body(
    firewall_startup_policy_source,
    "firewall_startup_policy_listener_stop_error_errno("
)
stop_policy = function_body(
    firewall_startup_policy_source,
    "firewall_startup_policy_stop_protected_listeners_if_denied("
)
start_status = function_body(
    firewall_startup_policy_source,
    "firewall_startup_policy_protected_listener_start_status("
)
assert "start_allowed == 1" in stop_policy
assert "start_allowed == 1" in start_status
runtime_mode_state = function_body(
    firewall_startup_policy_source,
    "firewall_startup_policy_runtime_listener_mode_state_after_refresh("
)
assert "listeners_allowed == 1" in runtime_mode_state
assert "listeners_allowed == 0" in runtime_mode_state
assert "return FIREWALL_STARTUP_RUNTIME_MODE_UNVERIFIED;" in runtime_mode_state
assert "listener_groups_contained != 1" in runtime_mode_state
assert "if (status > 0)" in stop_errno
assert "if (status == INT_MIN)" in stop_errno
assert "if (status < -1)" in stop_errno
assert "operation_errno > 0 ? operation_errno : EIO" in stop_errno
for marker in (
    "test_runtime_listener_mode_state_rejects_noncanonical_containment",
    "test_runtime_listener_mode_state_fails_closed_on_noncanonical_grant",
    "test_runtime_listener_stop_noncanonical_allow_status_fails_closed",
    "test_runtime_listener_stop_normalizes_status_before_errno",
    "runtime_listener_stop_positive_status_with_other_errno",
    "runtime_listener_stop_negative_errno_without_errno",
    "runtime_listener_stop_int_min_with_other_errno",
):
    assert marker in firewall_startup_test_source, (
        "runtime listener stop status regression missing: " + marker
    )
