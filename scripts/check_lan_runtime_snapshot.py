#!/usr/bin/env python3
"""Check that LAN runtime gateway selectors are read as one NVRAM generation."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_lan.c").read_text()
POLICY = (ROOT / "trunk/user/rc/src/lan_dhcp_callback_policy.h").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/lan_dhcp_callback_policy.c").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    quote = None
    escaped = False
    line_comment = False
    block_comment = False
    index = brace
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if line_comment:
            if char == "\n":
                line_comment = False
        elif block_comment:
            if char == "*" and next_char == "/":
                block_comment = False
                index += 1
        elif quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = None
        elif char == "/" and next_char == "/":
            line_comment = True
            index += 1
        elif char == "/" and next_char == "*":
            block_comment = True
            index += 1
        elif char in ('"', "'"):
            quote = char
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:index]
        index += 1
    raise AssertionError(f"unterminated function: {signature}")


snapshot = function_body(SOURCE, "lan_dhcp_runtime_snapshot_copy(")
snapshot_compact = "".join(snapshot.split())
assert "struct rc_wan_nvram_snapshot_field fields[11];" in snapshot
for index, key in (
    (0, "lan_ipaddr"),
    (1, "lan_netmask"),
    (2, "lan_domain"),
    (3, "dhcp_gateway_x"),
    (4, "lan_gateway"),
    (5, "lan_ipaddr_t"),
    (6, "lan_netmask_t"),
    (7, "lan_domain_t"),
    (8, "lan_gateway_t"),
    (9, "wan_route_x"),
    (10, "dhcp_enable_x"),
):
    assert f'fields[{index}].param_name="{key}";' in snapshot_compact
assert "rc_wan_nvram_copy_snapshot(fields,11," in snapshot_compact

update = function_body(SOURCE, "update_lan_status_with_startup_identity(int is_auto,")
update_compact = "".join(update.split())
assert "get_ap_mode_status(" not in update
assert "is_dhcpd_enabled_status(" not in update
snapshot_read = update.index("lan_dhcp_runtime_snapshot_copy(&snapshot)")
identity_match = update.index("lan_dhcp_runtime_snapshot_matches_startup_interface(")
identity_fail_closed = update.index("lan_interface_start_status = status;", identity_match)
mode_read = update.index("rc_ap_mode_read_status(")
mode_resolve = update.index("lan_dhcp_runtime_mode_resolve(")
gateway_resolve = update.index("lan_dhcp_runtime_gateway_resolve(")
metadata_publish = update.index("lan_dhcp_nvram_state_publish(")
assert snapshot_read < identity_match < identity_fail_closed < mode_read < mode_resolve < gateway_resolve < metadata_publish
assert "startup_address" in update and "startup_netmask" in update and "startup_route_mode" in update
assert "snapshot.static_address" in update and "snapshot.static_netmask" in update and "snapshot.route_mode" in update
assert "snapshot.dhcp_enabled" in update
legacy_update = function_body(SOURCE, "\\nint\\nupdate_lan_status(int is_auto)\\n{")
assert "update_lan_status_with_startup_identity(is_auto,NULL,NULL,NULL)" in "".join(legacy_update.split())
startup = function_body(SOURCE, "start_lan(int is_ap_mode, int do_wait)")
assert startup.count("update_lan_status_with_startup_identity(") == 2
assert "lan_ipaddr, lan_netmsk, wan_route_mode" in startup
assert "lan_up_manual_with_snapshot(" in startup
manual = function_body(SOURCE, "lan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,")
assert "update_lan_status_with_startup_identity(0,startup_address,startup_netmask,startup_route_mode)" in "".join(manual.split())
public_manual = function_body(SOURCE, "lan_up_manual(char *lan_ifname, char *lan_dname)")
assert "lan_up_manual_with_snapshot(lan_ifname,lan_dname,gateway_ip,dns1_ip,dns2_ip,NULL,NULL,NULL)" in "".join(public_manual.split())
assert "lan_dhcp_runtime_snapshot_matches_startup_interface" in POLICY
assert "test_runtime_gateway_mode_uses_coherent_snapshot" in TEST
assert "test_runtime_gateway_mode_uses_coherent_snapshot();" in TEST
assert "test_runtime_snapshot_must_match_configured_interface_generation" in TEST
assert "test_runtime_snapshot_must_match_configured_interface_generation();" in TEST

print("LAN runtime AP/router and DHCP selectors share one NVRAM snapshot: PASS")
