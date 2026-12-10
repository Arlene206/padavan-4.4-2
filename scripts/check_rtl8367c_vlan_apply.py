#!/usr/bin/env python3
"""Check RTL8367C VLAN apply status propagation through the switch ioctl."""

from pathlib import Path
import re

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
HAL = ROOT / "rtl8367c/rtk_hal.c"
SWITCH = ROOT / "ra_switch.c"
POLICY = ROOT / "rtl8367c/rtl8367c_vlan_apply_policy.h"
TEST = ROOT / "tests/rtl8367c_vlan_apply_policy.c"
WORKFLOW = Path(".github/workflows/rtl8367c-vlan-apply-status.yml")


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


hal = HAL.read_text(encoding="utf-8")
switch = SWITCH.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
workflow = WORKFLOW.read_text(encoding="utf-8")

assert '#include "rtl8367c_vlan_apply_policy.h"' in hal
clear = function_body(hal, "rtl8367c_clear_vlan(void *context")
pvid = function_body(hal, "rtl8367c_set_vlan_pvid(void *context")
publish = function_body(hal, "rtl8367c_publish_vlan(void *context")
assert "return rtk_vlan_set((rtk_vlan_t)vid, &empty);" in clear
assert "return rtk_vlan_portPvid_set((rtk_port_t)port, (rtk_vlan_t)vid, 0);" in pvid
assert "return rtk_vlan_set((rtk_vlan_t)vid, vlan);" in publish

apply_vlan = function_body(hal, "int rtk_hal_set_vlan(struct ra_switch_ioctl_data *data)")
assert "rtl8367c_vlan_apply_status(" in apply_vlan
assert "rtl8367c_clear_vlan" in apply_vlan
assert "rtl8367c_set_vlan_pvid" in apply_vlan
assert "rtl8367c_publish_vlan" in apply_vlan
assert "return 0;" not in apply_vlan

policy_body = function_body(policy, "rtl8367c_vlan_apply_status(")
assert policy_body.index("status = clear_vlan(context, vid);") < policy_body.index("for (logical_port")
assert "if (status != 0)\n        return status;" in policy_body
assert "status = set_pvid(context, physical_port, vid);" in policy_body
assert "return publish_vlan(context, vid);" in policy_body

ioctl = function_body(switch, "int sw_ioctl(struct ra_switch_ioctl_data *ioctl_data)")
case = ioctl.index("case SW_IOCTL_SET_VLAN:")
assert re.search(r"ret\s*=\s*rtk_hal_set_vlan\(ioctl_data\)\s*;", ioctl[case:])

for token in (
    "test_success_maps_logical_wan_lan_ports_and_publishes();",
    "test_clear_error_stops_before_pvid_or_publish();",
    "test_pvid_error_stops_remaining_ports_and_publish();",
    "test_publish_error_is_returned();",
    "test_missing_callback_fails_closed();",
    "RTL8367C VLAN apply status policy: PASS",
):
    assert token in test, token

for path in (
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/rtl8367c/rtk_hal.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/ra_switch.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/rtl8367c/rtl8367c_vlan_apply_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/rtl8367c_vlan_apply_policy.c",
    "scripts/check_rtl8367c_vlan_apply.py",
    ".github/workflows/rtl8367c-vlan-apply-status.yml",
):
    assert workflow.count('"' + path + '"') >= 2, ("missing push/PR path", path)

print("RTL8367C VLAN apply status source contract: PASS")
