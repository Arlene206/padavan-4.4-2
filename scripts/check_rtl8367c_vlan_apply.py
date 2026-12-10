#!/usr/bin/env python3
"""Check RTL8367C VLAN apply status propagation through the switch ioctl."""

from pathlib import Path
import re

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
HAL = ROOT / "rtl8367c/rtk_hal.c"
SWITCH = ROOT / "ra_switch.c"
POLICY = ROOT / "rtl8367c/rtl8367c_vlan_apply_policy.h"
MODE_POLICY = ROOT / "rtl8367c/rtl8367c_vlan_mode_policy.h"
TEST = ROOT / "tests/rtl8367c_vlan_apply_policy.c"
MODE_TEST = ROOT / "tests/rtl8367c_vlan_mode_policy.c"
HAL_HEADER = ROOT / "rtl8367c/include/rtk_hal.h"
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
mode_policy = MODE_POLICY.read_text(encoding="utf-8")
mode_test = MODE_TEST.read_text(encoding="utf-8")
hal_header = HAL_HEADER.read_text(encoding="utf-8")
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

# The other VLAN-control ioctls also return the underlying RTL8367 status.
get_phy = function_body(hal, "int rtk_hal_get_phy_status(struct ra_switch_ioctl_data *data)")
assert "status = rtk_port_phyStatus_get(data->port, &linkStatus, &speed," in get_phy
assert get_phy.index("if (status != RT_ERR_OK)") < get_phy.index("if (linkStatus == 1)")
assert get_phy.index("return status;") < get_phy.index("if (linkStatus == 1)")
assert "RT_ERR_NULL_POINTER" in get_phy
qos_handlers = (
    "rtk_hal_qos_en",
    "rtk_hal_qos_set_table2type",
    "rtk_hal_qos_get_table2type",
    "rtk_hal_qos_set_port2table",
    "rtk_hal_qos_get_port2table",
    "rtk_hal_qos_set_port2pri",
    "rtk_hal_qos_get_port2pri",
    "rtk_hal_qos_set_dscp2pri",
    "rtk_hal_qos_get_dscp2pri",
    "rtk_hal_qos_get_pri2queue",
    "rtk_hal_qos_get_queue_weight",
)
for name in qos_handlers:
    body = function_body(hal, "int " + name + "(")
    assert "return status;" in body or "return RT_ERR_OK;" in body, name
for command, function in (
    ("SW_IOCTL_QOS_EN", "rtk_hal_qos_en"),
    ("SW_IOCTL_QOS_SET_TABLE2TYPE", "rtk_hal_qos_set_table2type"),
    ("SW_IOCTL_QOS_GET_TABLE2TYPE", "rtk_hal_qos_get_table2type"),
    ("SW_IOCTL_QOS_SET_PORT2TABLE", "rtk_hal_qos_set_port2table"),
    ("SW_IOCTL_QOS_GET_PORT2TABLE", "rtk_hal_qos_get_port2table"),
    ("SW_IOCTL_QOS_SET_PORT2PRI", "rtk_hal_qos_set_port2pri"),
    ("SW_IOCTL_QOS_GET_PORT2PRI", "rtk_hal_qos_get_port2pri"),
    ("SW_IOCTL_QOS_SET_DSCP2PRI", "rtk_hal_qos_set_dscp2pri"),
    ("SW_IOCTL_QOS_GET_DSCP2PRI", "rtk_hal_qos_get_dscp2pri"),
    ("SW_IOCTL_QOS_GET_PRI2QUEUE", "rtk_hal_qos_get_pri2queue"),
    ("SW_IOCTL_QOS_GET_QUEUE_WEIGHT", "rtk_hal_qos_get_queue_weight"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])
for name in qos_handlers:
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)

set_pri_queue = function_body(hal, "int rtk_hal_qos_set_pri2queue(struct ra_switch_ioctl_data *data)")
assert "if ((unsigned int)data->qos_queue_num >= 8U)" in set_pri_queue
assert set_pri_queue.index("rtk_qos_priMap_get(8, &pri2qid)") < set_pri_queue.index("pri2qid.pri2queue[data->qos_queue_num] =")
assert set_pri_queue.index("return status;") < set_pri_queue.index("pri2qid.pri2queue[data->qos_queue_num] =")
assert "status = rtk_qos_priMap_set(8, &pri2qid);" in set_pri_queue
set_queue_weight = function_body(hal, "int rtk_hal_qos_set_queue_weight(struct ra_switch_ioctl_data *data)")
assert "if ((unsigned int)data->qos_queue_num >= 8U)" in set_queue_weight
assert set_queue_weight.index("if (status != RT_ERR_OK)") < set_queue_weight.index("qweights.weights[data->qos_queue_num] =")
assert set_queue_weight.index("return status;") < set_queue_weight.index("qweights.weights[data->qos_queue_num] =")
assert "status = rtk_qos_schedulingQueue_set(data->port, &qweights);" in set_queue_weight
for name in ("rtk_hal_qos_set_pri2queue", "rtk_hal_qos_set_queue_weight"):
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)
for command, function in (
    ("SW_IOCTL_QOS_SET_PRI2QUEUE", "rtk_hal_qos_set_pri2queue"),
    ("SW_IOCTL_QOS_SET_QUEUE_WEIGHT", "rtk_hal_qos_set_queue_weight"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])

get_phy_reg = function_body(hal, "int rtk_hal_get_phy_reg(struct ra_switch_ioctl_data *data)")
assert "status = rtk_port_phyReg_get(data->port, data->reg_addr, &value);" in get_phy_reg
assert get_phy_reg.index("if (status != RT_ERR_OK)") < get_phy_reg.index("Get:")
set_phy_reg = function_body(hal, "int rtk_hal_set_phy_reg(struct ra_switch_ioctl_data *data)")
assert "status = rtk_port_phyReg_set(data->port, data->reg_addr, data->reg_val);" in set_phy_reg
assert "return status;" in set_phy_reg
test_phy = function_body(hal, "int rtk_hal_set_phy_test_mode(struct ra_switch_ioctl_data *data)")
assert "status = rtk_port_phyTestMode_set(data->port, data->mode);" in test_phy
assert "return status;" in test_phy
for name in ("rtk_hal_get_phy_reg", "rtk_hal_set_phy_reg", "rtk_hal_set_phy_test_mode"):
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)
for command, function in (
    ("SW_IOCTL_GET_PHY_REG", "rtk_hal_get_phy_reg"),
    ("SW_IOCTL_SET_PHY_REG", "rtk_hal_set_phy_reg"),
    ("SW_IOCTL_SET_PHY_TEST_MODE", "rtk_hal_set_phy_test_mode"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])

clear_table = function_body(hal, "int rtk_hal_clear_table(void)")
assert "return status;" in clear_table
assert "status = rtk_l2_table_clear();" in clear_table
add_table = function_body(hal, "int rtk_hal_add_table(struct ra_switch_ioctl_data *data)")
assert "if (!data)" in add_table and "RT_ERR_NULL_POINTER" in add_table
assert "status = rtk_l2_addr_add(&mac, &l2_entry);" in add_table
assert add_table.rindex("return status;") > add_table.index("rtk_l2_addr_add(")
del_table = function_body(hal, "int rtk_hal_del_table(struct ra_switch_ioctl_data *data)")
assert "status = rtk_l2_addr_del(&mac, &l2_entry);" in del_table
assert del_table.rindex("return status;") > del_table.index("rtk_l2_addr_del(")
mirror = function_body(hal, "int rtk_hal_set_port_mirror(struct ra_switch_ioctl_data *data)")
assert "status = rtk_mirror_portIso_set(ENABLED);" in mirror
assert mirror.index("return status;") < mirror.index("rtk_mirror_portBased_set(")
assert "status = rtk_mirror_portBased_set(data->port, &rx_portmask, &tx_portmask);" in mirror
assert mirror.rindex("return status;") > mirror.index("rtk_mirror_portBased_set(")
for name in ("rtk_hal_clear_table", "rtk_hal_add_table", "rtk_hal_del_table", "rtk_hal_set_port_mirror"):
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)
for command, function in (
    ("SW_IOCTL_CLEAR_TABLE", "rtk_hal_clear_table"),
    ("SW_IOCTL_ADD_L2_ADDR", "rtk_hal_add_table"),
    ("SW_IOCTL_DEL_L2_ADDR", "rtk_hal_del_table"),
    ("SW_IOCTL_SET_PORT_MIRROR", "rtk_hal_set_port_mirror"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])

dump_vlan = function_body(hal, "int rtk_hal_dump_vlan(void)")
assert dump_vlan.index("status = rtk_vlan_get((rtk_vlan_t)i, &vlan);") < dump_vlan.index("if (status != RT_ERR_OK)")
assert dump_vlan.index("return status;") < dump_vlan.index("RTK_PORTMASK_IS_PORT_SET")
assert "return RT_ERR_OK;" in dump_vlan
clear_vlan = function_body(hal, "int rtk_hal_clear_vlan(void)")
assert "return rtk_vlan_reset();" in clear_vlan
tag_vlan = function_body(hal, "int rtk_hal_vlan_tag(struct ra_switch_ioctl_data *data)")
assert tag_vlan.index("status = rtk_vlan_get(data->vid, &vlan);") < tag_vlan.index("return status;")
assert "status = rtk_vlan_set(data->vid, &vlan);" in tag_vlan
assert tag_vlan.rindex("return status;") > tag_vlan.index(
    "status = rtk_vlan_set(data->vid, &vlan);"
)
mode_get = function_body(hal, "rtl8367c_vlan_mode_get(void *context")
mode_set = function_body(hal, "rtl8367c_vlan_mode_set(void *context")
assert "return rtk_vlan_get((rtk_vlan_t)vid, vlan);" in mode_get
assert "return rtk_vlan_set((rtk_vlan_t)vid, vlan);" in mode_set
mode_apply = function_body(mode_policy, "rtl8367c_vlan_mode_apply(")
assert mode_apply.index("get_vlan(context, 1U)") < mode_apply.index("get_vlan(context, 2U)")
assert mode_apply.index("get_vlan(context, 2U)") < mode_apply.index("set_vlan(context, 1U")
assert mode_apply.index("set_vlan(context, 1U") < mode_apply.index("set_vlan(context, 2U")
assert "return status;" in mode_apply
mode_entrypoint = function_body(hal, "int rtk_hal_vlan_mode(struct ra_switch_ioctl_data *data)")
assert "rtl8367c_vlan_mode_apply(" in mode_entrypoint
for name in ("rtk_hal_clear_vlan", "rtk_hal_vlan_tag", "rtk_hal_vlan_mode"):
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)
phy_ioctl = ioctl.index("case SW_IOCTL_GET_PHY_STATUS:")
assert re.search(r"ret\s*=\s*rtk_hal_get_phy_status\(ioctl_data\)\s*;", ioctl[phy_ioctl:])
dump_ioctl = ioctl.index("case SW_IOCTL_DUMP_VLAN:")
assert re.search(r"ret\s*=\s*rtk_hal_dump_vlan\(\)\s*;", ioctl[dump_ioctl:])

for command, function in (
    ("SW_IOCTL_CLEAR_VLAN", "rtk_hal_clear_vlan"),
    ("SW_IOCTL_VLAN_TAG", "rtk_hal_vlan_tag"),
    ("SW_IOCTL_SET_VLAN_MODE", "rtk_hal_vlan_mode"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])

for token in (
    "test_ivl_reads_both_entries_before_setting_them();",
    "test_svl_uses_distinct_vlan_two_fid();",
    "test_first_get_error_stops_before_second_get_or_any_write();",
    "test_second_get_error_stops_before_any_write();",
    "test_first_set_error_stops_before_second_write();",
    "test_second_set_error_is_returned();",
    "test_invalid_mode_and_missing_callbacks_fail_closed();",
    "RTL8367C VLAN mode status policy: PASS",
):
    assert token in mode_test, token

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
