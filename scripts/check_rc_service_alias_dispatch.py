#!/usr/bin/env python3
"""Keep context-sensitive restart applets on PID 1's serialized dispatch path."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC = (ROOT / "trunk/user/rc/src/rc.c").read_text()
LAN = (ROOT / "trunk/user/rc/src/net_lan.c").read_text()
STOR = (ROOT / "trunk/user/rc/src/services_stor.c").read_text()
SERVICES_EX = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
SERVICES = (ROOT / "trunk/user/rc/src/services.c").read_text()
BTN = (ROOT / "trunk/user/rc/src/btn_action.c").read_text()
NOTIFY_RC = (ROOT / "trunk/user/shared/src/notify_rc.h").read_text()


def block_body(source: str, opening_brace: int) -> tuple[str, int]:
    """Return a C block body and the position of its matching closing brace."""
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
                return source[opening_brace + 1 : pos], pos
        pos += 1
    raise AssertionError("unterminated C block")


def body_after(source: str, marker: str) -> tuple[str, int]:
    if source.count(marker) != 1:
        raise AssertionError(f"expected one source marker: {marker}")
    start = source.index(marker)
    opening = source.index("{", start)
    return block_body(source, opening)


def compact(source: str) -> str:
    return re.sub(r"\s+", "", source)


# A short-lived RC applet does not own PID 1's checked AP/router mode context.
alias, _ = body_after(RC, 'else if (!strcmp(base, "restart_dhcpd"))')
alias_compact = compact(alias)
assert "notify_rc_status(RCN_RESTART_DHCPD)" in alias_compact
assert "restart_dhcpd(" not in alias_compact
assert "update_hosts_ap(" not in alias_compact

# PID 1 is the only place that performs the AP-mode host refresh and
# conditionally restarts DNSMasq after a successful refresh.
dispatch, _ = body_after(
    RC, "else if (strcmp(entry->d_name, RCN_RESTART_DHCPD) == 0)"
)
dispatch_compact = compact(dispatch)
assert dispatch_compact.count("restart_dhcpd()") == 2
assert "get_ap_mode_status(&is_ap_mode)" in dispatch

mode_error, mode_error_end = body_after(dispatch, "if (ap_mode_status != 0)")
assert "restart_dhcpd()" not in mode_error
assert "rc_notify_merge_action_result" in mode_error
assert "action_result, ap_mode_status" in mode_error

ap_body, ap_close = body_after(dispatch, "else if (is_ap_mode)")
assert dispatch.index("else if (is_ap_mode)") > mode_error_end
ap_compact = compact(ap_body)
assert "update_hosts_ap()" in ap_compact
assert "action_result, hosts_status" in ap_body
assert "if(hosts_status==0)" in ap_compact
assert ap_compact.count("restart_dhcpd()") == 1
assert ap_compact.index("if(hosts_status==0)") < ap_compact.index("restart_dhcpd()")

after_ap = dispatch[ap_close + 1 :]
router_match = re.match(r"\s*else\s*\{", after_ap)
assert router_match, "router-mode branch must remain paired with the AP-mode branch"
router_open = ap_close + 1 + router_match.end() - 1
router_body, _ = block_body(dispatch, router_open)
assert router_body.count("restart_dhcpd()") == 1

# Full radio restarts stop and reload substantial shared driver state. Keep
# these operations in PID 1's notification loop so concurrent band restarts
# are processed in one serialized dispatcher rather than independent applets.
for alias_name, event_name, direct_call in (
    ("radio2_restart", "RCN_RESTART_WIFI2", "restart_wifi_rt("),
    ("radio5_restart", "RCN_RESTART_WIFI5", "restart_wifi_wl("),
):
    alias, _ = body_after(RC, f'else if (!strcmp(base, "{alias_name}"))')
    alias_compact = compact(alias)
    assert f"notify_rc_status({event_name})" in alias_compact
    assert direct_call not in alias_compact

# The restart captures its scheduled radio target together with the mode
# and AP-client selectors; PID 1 must not pre-read a separate NVRAM generation.
for event_name, restart_call in (
    ("RCN_RESTART_WIFI2", "restart_wifi_rt(0, 1)"),
    ("RCN_RESTART_WIFI5", "restart_wifi_wl(0, 1)"),
):
    dispatch, _ = body_after(
        RC, f"else if (!strcmp(entry->d_name, {event_name}))"
    )
    dispatch_compact = compact(dispatch)
    assert "wireless_radio_restart_target_status(" not in dispatch_compact
    assert compact(restart_call) in dispatch_compact

# Samba and MiniDLNA depend on bridge readiness stored in PID 1's address space.
# A short-lived RC applet has only the default EIO readiness value and must not
# call these start/restart entry points directly.
assert "static int lan_interface_start_status = EIO;" in LAN
samba_start, _ = body_after(STOR, "int run_samba(void)")
assert "samba_require_lan_interface_ready" in samba_start
samba_gate, _ = body_after(
    SERVICES_EX, "samba_require_lan_interface_ready(const char *operation)"
)
assert "lan_interface_readiness_status()" in samba_gate

mini_start, _ = body_after(
    STOR, "run_dms_with_enable_state(int force_rescan, int service_enabled)"
)
mini_restart, _ = body_after(STOR, "restart_dms(int force_rescan)")
assert "lan_interface_readiness_status()" in mini_start
assert "lan_interface_readiness_status()" in mini_restart

for alias_name, event_name, direct_call in (
    ("run_samba", "RCN_RESTART_SMBD", "restart_smbd("),
    ("run_minidlna", "RCN_RESTART_DMS", "restart_dms("),
):
    alias, _ = body_after(RC, f'else if (!strcmp(base, "{alias_name}"))')
    alias_compact = compact(alias)
    assert f"notify_rc_status({event_name})" in alias_compact
    assert direct_call not in alias_compact

for event_name, restart_call in (
    ("RCN_RESTART_SMBD", "restart_smbd()"),
    ("RCN_RESTART_DMS", "restart_dms(0)"),
):
    dispatch, _ = body_after(
        RC, f"else if (strcmp(entry->d_name, {event_name}) == 0)"
    )
    dispatch_compact = compact(dispatch)
    assert compact(restart_call) in dispatch_compact
    assert "rc_notify_merge_action_result" in dispatch_compact

# networkmap restart also consults the PID 1-only br0 readiness snapshot.
networkmap_restart, _ = body_after(SERVICES, "restart_networkmap_unlocked(void)")
networkmap_gate, _ = body_after(
    SERVICES, "services_lan_bound_service_start_status(const char *service_name)"
)
assert 'services_lan_bound_service_start_status("networkmap")' in networkmap_restart
assert "lan_interface_readiness_status()" in networkmap_gate

networkmap_alias, _ = body_after(
    RC, 'else if (!strcmp(base, "restart_networkmap"))'
)
assert "notify_rc_status(RCN_RESTART_NETWORKMAP)" in compact(networkmap_alias)
assert "restart_networkmap(" not in compact(networkmap_alias)
networkmap_dispatch, _ = body_after(
    RC, "else if (strcmp(entry->d_name, RCN_RESTART_NETWORKMAP) == 0)"
)
assert "restart_networkmap()" in compact(networkmap_dispatch)
assert "rc_notify_merge_action_result" in networkmap_dispatch

# Manual radio, radio-enable and guest-enable operations can restart shared
# driver state or change bridge membership. RC applets and gpio_btn are
# short-lived processes, so they must enqueue the transition for PID 1 rather
# than race its scheduled-radio and full-restart notifications.
manual_aliases = (
    ("radio2_toggle", "RCN_MANUAL_WIFI_RT_POWER_TOGGLE"),
    ("radio2_toggle_on", "RCN_MANUAL_WIFI_RT_POWER_ON"),
    ("radio2_toggle_off", "RCN_MANUAL_WIFI_RT_POWER_OFF"),
    ("radio2_enable", "RCN_MANUAL_WIFI_RT_ENABLE_ON"),
    ("radio2_disable", "RCN_MANUAL_WIFI_RT_ENABLE_OFF"),
    ("radio2_guest_enable", "RCN_MANUAL_WIFI_RT_GUEST_ENABLE"),
    ("radio2_guest_disable", "RCN_MANUAL_WIFI_RT_GUEST_DISABLE"),
    ("radio5_toggle", "RCN_MANUAL_WIFI_WL_POWER_TOGGLE"),
    ("radio5_toggle_on", "RCN_MANUAL_WIFI_WL_POWER_ON"),
    ("radio5_toggle_off", "RCN_MANUAL_WIFI_WL_POWER_OFF"),
    ("radio5_enable", "RCN_MANUAL_WIFI_WL_ENABLE_ON"),
    ("radio5_disable", "RCN_MANUAL_WIFI_WL_ENABLE_OFF"),
    ("radio5_guest_enable", "RCN_MANUAL_WIFI_WL_GUEST_ENABLE"),
    ("radio5_guest_disable", "RCN_MANUAL_WIFI_WL_GUEST_DISABLE"),
)
for alias_name, event_name in manual_aliases:
    alias, _ = body_after(RC, f'else if (!strcmp(base, "{alias_name}"))')
    alias_compact = compact(alias)
    assert f"notify_rc_status({event_name})" in alias_compact
    assert "rc_manual_toggle_radio_status(" not in alias_compact
    assert "rc_manual_change_radio_status(" not in alias_compact
    assert "manual_change_guest_" not in alias_compact
    assert f'#define {event_name} ' in NOTIFY_RC

manual_dispatches = (
    ("RCN_MANUAL_WIFI_RT_POWER_TOGGLE", "rc_manual_toggle_radio_status(0, -1)"),
    ("RCN_MANUAL_WIFI_RT_POWER_ON", "rc_manual_toggle_radio_status(0, 1)"),
    ("RCN_MANUAL_WIFI_RT_POWER_OFF", "rc_manual_toggle_radio_status(0, 0)"),
    ("RCN_MANUAL_WIFI_RT_ENABLE_TOGGLE", "rc_manual_change_radio_status(0, -1)"),
    ("RCN_MANUAL_WIFI_RT_ENABLE_ON", "rc_manual_change_radio_status(0, 1)"),
    ("RCN_MANUAL_WIFI_RT_ENABLE_OFF", "rc_manual_change_radio_status(0, 0)"),
    ("RCN_MANUAL_WIFI_RT_GUEST_TOGGLE", "manual_change_guest_rt(-1)"),
    ("RCN_MANUAL_WIFI_RT_GUEST_ENABLE", "manual_change_guest_rt(1)"),
    ("RCN_MANUAL_WIFI_RT_GUEST_DISABLE", "manual_change_guest_rt(0)"),
    ("RCN_MANUAL_WIFI_WL_POWER_TOGGLE", "rc_manual_toggle_radio_status(1, -1)"),
    ("RCN_MANUAL_WIFI_WL_POWER_ON", "rc_manual_toggle_radio_status(1, 1)"),
    ("RCN_MANUAL_WIFI_WL_POWER_OFF", "rc_manual_toggle_radio_status(1, 0)"),
    ("RCN_MANUAL_WIFI_WL_ENABLE_TOGGLE", "rc_manual_change_radio_status(1, -1)"),
    ("RCN_MANUAL_WIFI_WL_ENABLE_ON", "rc_manual_change_radio_status(1, 1)"),
    ("RCN_MANUAL_WIFI_WL_ENABLE_OFF", "rc_manual_change_radio_status(1, 0)"),
    ("RCN_MANUAL_WIFI_WL_GUEST_TOGGLE", "manual_change_guest_wl(-1)"),
    ("RCN_MANUAL_WIFI_WL_GUEST_ENABLE", "manual_change_guest_wl(1)"),
    ("RCN_MANUAL_WIFI_WL_GUEST_DISABLE", "manual_change_guest_wl(0)"),
)
for event_name, operation in manual_dispatches:
    dispatch, _ = body_after(RC, f"else if (!strcmp(entry->d_name, {event_name}))")
    dispatch_compact = compact(dispatch)
    assert compact(operation) in dispatch_compact
    assert "rc_notify_merge_action_result" in dispatch

button_actions = (
    ("ez_action_toggle_wifi2(void)", "RCN_MANUAL_WIFI_RT_POWER_TOGGLE"),
    ("ez_action_toggle_wifi5(void)", "RCN_MANUAL_WIFI_WL_POWER_TOGGLE"),
    ("ez_action_change_wifi2(void)", "RCN_MANUAL_WIFI_RT_ENABLE_TOGGLE"),
    ("ez_action_change_wifi5(void)", "RCN_MANUAL_WIFI_WL_ENABLE_TOGGLE"),
    ("ez_action_change_guest_wifi2(void)", "RCN_MANUAL_WIFI_RT_GUEST_TOGGLE"),
    ("ez_action_change_guest_wifi5(void)", "RCN_MANUAL_WIFI_WL_GUEST_TOGGLE"),
)
queue_helper, _ = body_after(BTN, "ez_action_queue_wifi_event(const char *action, const char *event_name)")
assert "notify_rc_status(event_name)" in queue_helper
for function_name, event_name in button_actions:
    button, _ = body_after(BTN, function_name)
    assert f"ez_action_queue_wifi_event(" in button and event_name in button
    assert "manual_toggle_radio_" not in button
    assert "manual_change_radio_" not in button
    assert "manual_change_guest_" not in button

print("RC context-sensitive service alias PID 1 dispatch contracts: PASS")
