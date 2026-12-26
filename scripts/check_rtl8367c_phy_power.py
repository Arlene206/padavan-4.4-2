#!/usr/bin/env python3
"""Check RTL8367C multi-PHY enable failure recovery and caller status handling."""

from pathlib import Path
import re

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
source = (ROOT / "ra_switch.c").read_text(encoding="utf-8")
api_source = (ROOT / "rtl8367c/port.c").read_text(encoding="utf-8")
hal_source = (ROOT / "rtl8367c/rtk_hal.c").read_text(encoding="utf-8")
hal_header = (ROOT / "rtl8367c/include/rtk_hal.h").read_text(encoding="utf-8")
policy = (ROOT / "rtl8367c_phy_power_policy.h").read_text(encoding="utf-8")
test = (ROOT / "tests/rtl8367c_phy_power_policy.c").read_text(encoding="utf-8")
userland = Path("trunk/user/rc/src/switch_rtl8367.c").read_text(encoding="utf-8")
workflow = Path(".github/workflows/rtl8367c-phy-power-failure.yml").read_text(
    encoding="utf-8"
)


def function_body(text, signature):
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


def require_checked_assignment(body, function):
    match = re.search(
        r"\bstatus\s*=\s*" + re.escape(function) + r"\s*\([^;]*\)\s*;",
        body,
    )
    assert match, "missing checked assignment: " + function
    tail = body[match.end():]
    assert re.match(
        r"\s*if\s*\(\s*status\s*!=\s*RT_ERR_OK\s*\)\s*"
        r"(?:\{\s*[^{}]*?\breturn\s+status\s*;\s*\}|return\s+status\s*;)",
        tail,
        re.DOTALL,
    ), "status must be checked and returned immediately: " + function


def require_all_checked_assignments(body, function, expected_count):
    matches = list(re.finditer(
        r"\bstatus\s*=\s*" + re.escape(function) + r"\s*\([^;]*\)\s*;",
        body,
    ))
    assert len(matches) == expected_count, (function, len(matches), expected_count)
    for match in matches:
        tail = body[match.end():]
        assert re.match(
            r"\s*if\s*\(\s*status\s*!=\s*RT_ERR_OK\s*\)\s*"
            r"(?:\{\s*[^{}]*?\breturn\s+status\s*;\s*\}|return\s+status\s*;)",
            tail,
            re.DOTALL,
        ), "status must be checked and returned immediately: " + function


# The SDK performs a bulk port enable first, then per-PHY MDIO updates. The
# latter return immediately on an error, so a prefix of ports may be changed.
api = function_body(api_source, "rtk_port_phyEnableAll_set(rtk_enable_t enable)")
bulk = api.index("rtl8367c_setAsicPortEnableAll(enable)")
scan = api.index("RTK_SCAN_ALL_LOG_PORT(port)")
assert bulk < scan
assert "rtk_port_phyReg_get(port, PHY_CONTROL_REG, &data)) != RT_ERR_OK)\n                return retVal;" in api
assert "rtk_port_phyReg_set(port, PHY_CONTROL_REG, data)) != RT_ERR_OK)\n                return retVal;" in api

assert '#include "rtl8367c_phy_power_policy.h"' in source
adapter = function_body(source, "rtl8367s_phy_power_set(void *context, int power_on)")
assert "rtk_port_phyEnableAll_set(power_on ? ENABLED : DISABLED)" in adapter
recovery = function_body(source, "rtl8367s_phy_enable_all(void)")
assert "rtl8367c_phy_power_enable_with_rollback(" in recovery
assert "rtl8367s_phy_power_set" in recovery
assert "rollback_status" in recovery
assert "pr_err(" in recovery

# Switch initialization must propagate ASIC/VLAN/PVID errors and remain retryable.
hal_init = function_body(hal_source, "int rtk_hal_switch_init(void)")
require_all_checked_assignments(hal_init, "rtk_switch_init", 1)
require_all_checked_assignments(hal_init, "rtk_vlan_init", 1)
pvid_wrapper = function_body(
    hal_source, "int rtk_hal_vlan_portpvid_set(rtk_port_t port"
)
assert "return rtk_vlan_portPvid_set(port, pvid, priority);" in pvid_wrapper
assert "int rtk_hal_switch_init(void);" in hal_header
assert "int rtk_hal_vlan_portpvid_set(" in hal_header

switch_init = function_body(source, "int init_rtl8367s(void)")
require_all_checked_assignments(switch_init, "rtk_hal_switch_init", 1)
require_all_checked_assignments(switch_init, "rtk_vlan_set", 2)
require_all_checked_assignments(switch_init, "rtk_hal_vlan_portpvid_set", 9)
assert switch_init.count("switch_init = 1;") == 1
assert switch_init.index("switch_init = 1;") > switch_init.rindex("rtk_hal_vlan_portpvid_set(")

sgmii = function_body(source, "int set_rtl8367s_sgmii(void)")
require_checked_assignment(sgmii, "rtk_port_macForceLinkExt_set")
require_checked_assignment(sgmii, "rtk_port_sgmiiNway_set")
require_checked_assignment(sgmii, "rtl8367s_phy_enable_all")
rgmii = function_body(source, "int set_rtl8367s_rgmii(void)")
require_checked_assignment(rgmii, "rtk_port_macForceLinkExt_set")
require_checked_assignment(rgmii, "rtk_port_rgmiiDelayExt_set")
require_checked_assignment(rgmii, "rtl8367s_phy_enable_all")

wan_power = function_body(userland, "int phy_ports_wan_power(int power_on)")
assert "RTL8367_IOCTL_PORTS_WAN_LAN_POWER" in wan_power
assert "rtl8367_ioctl(" in wan_power

assert "status = set_power(context, 1);" in policy
assert "quiesce_status = set_power(context, 0);" in policy
assert "return status;" in policy
for token in (
    "test_success_does_not_issue_unnecessary_power_off();",
    "test_enable_failure_retries_power_off_and_preserves_primary_error();",
    "test_quiesce_failure_is_reported_without_masking_enable_error();",
    "test_missing_callback_fails_closed();",
):
    assert token in test, token

for path in (
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/ra_switch.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/rtl8367c_phy_power_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/rtl8367c_phy_power_policy.c",
    "scripts/check_rtl8367c_phy_power.py",
    ".github/workflows/rtl8367c-phy-power-failure.yml",
):
    assert workflow.count('"' + path + '"') >= 2, ("missing push/PR path", path)

print("RTL8367C PHY power failure recovery source contract: PASS")
