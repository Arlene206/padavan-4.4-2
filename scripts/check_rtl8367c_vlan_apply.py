#!/usr/bin/env python3
"""Check RTL8367C VLAN apply status propagation through the switch ioctl."""

from pathlib import Path
import re

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
HAL = ROOT / "rtl8367c/rtk_hal.c"
SWITCH = ROOT / "ra_switch.c"
RA_DBG_HEADER = ROOT / "ra_dbg_proc.h"
POLICY = ROOT / "rtl8367c/rtl8367c_vlan_apply_policy.h"
MODE_POLICY = ROOT / "rtl8367c/rtl8367c_vlan_mode_policy.h"
TEST = ROOT / "tests/rtl8367c_vlan_apply_policy.c"
MODE_TEST = ROOT / "tests/rtl8367c_vlan_mode_policy.c"
STEPS_POLICY = ROOT / "rtl8367c/rtl8367c_status_steps_policy.h"
STEPS_TEST = ROOT / "tests/rtl8367c_status_steps_policy.c"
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


LAN_RC = Path("trunk/user/rc/src/net_lan.c")
BRIDGE_POLICY = Path("trunk/user/rc/src/bridge_init_policy.h")
BRIDGE_TEST = Path("trunk/user/rc/src/tests/bridge_init_policy.c")
hal = HAL.read_text(encoding="utf-8")
switch = SWITCH.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
mode_policy = MODE_POLICY.read_text(encoding="utf-8")
mode_test = MODE_TEST.read_text(encoding="utf-8")
steps_policy = STEPS_POLICY.read_text(encoding="utf-8")
steps_test = STEPS_TEST.read_text(encoding="utf-8")
hal_header = HAL_HEADER.read_text(encoding="utf-8")
ra_dbg_header = RA_DBG_HEADER.read_text(encoding="utf-8")
workflow = WORKFLOW.read_text(encoding="utf-8")
lan_rc = LAN_RC.read_text(encoding="utf-8")
bridge_policy = BRIDGE_POLICY.read_text(encoding="utf-8")
bridge_test = BRIDGE_TEST.read_text(encoding="utf-8")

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

# Switch register and bandwidth ioctls must preserve the SDK result end-to-end.
for name in ("rtk_hal_set_ingress_rate", "rtk_hal_set_egress_rate"):
    body = function_body(hal, "int " + name + "(")
    assert "if (!data)" in body
    assert "return RT_ERR_NULL_POINTER;" in body
    assert "return ret;" in body
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)

read_reg = function_body(hal, "int rtk_hal_read_reg(struct ra_switch_ioctl_data *data)")
assert "if (!data)" in read_reg
assert "retVal = smi_read(data->reg_addr, &value);" in read_reg
assert "if (retVal != RT_ERR_OK)" in read_reg
assert read_reg.index("return retVal;") < read_reg.index("data->reg_val = value;")
assert read_reg.rindex("return retVal;") > read_reg.index("data->reg_val = value;")
write_reg = function_body(hal, "int rtk_hal_write_reg(struct ra_switch_ioctl_data *data)")
assert "if (!data)" in write_reg
assert "retVal = smi_write(data->reg_addr, data->reg_val);" in write_reg
assert "if (retVal != RT_ERR_OK)" in write_reg
assert "return retVal;" in write_reg
for name in ("rtk_hal_read_reg", "rtk_hal_write_reg"):
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)

for command, function in (
    ("SW_IOCTL_SET_EGRESS_RATE", "rtk_hal_set_egress_rate"),
    ("SW_IOCTL_SET_INGRESS_RATE", "rtk_hal_set_ingress_rate"),
    ("SW_IOCTL_READ_REG", "rtk_hal_read_reg"),
    ("SW_IOCTL_WRITE_REG", "rtk_hal_write_reg"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])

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

# IGMP/MLD setup and trunk control must stop at the first exact SDK error.
assert '#include "rtl8367c_status_steps_policy.h"' in hal
assert "rtl8367c_apply_steps_status(" in hal
igmp_step = function_body(hal, "rtl8367c_igmp_apply_step(void *context")
assert "rtk_igmp_init()" in igmp_step
assert "rtk_igmp_static_router_port_set(&igmp->router_ports)" in igmp_step
for protocol_call in (
    "rtk_igmp_protocol_set(UTP_PORT4, PROTOCOL_IGMPv1, IGMP_ACTION_FORWARD)",
    "rtk_igmp_protocol_set(UTP_PORT4, PROTOCOL_IGMPv2, IGMP_ACTION_FORWARD)",
    "rtk_igmp_protocol_set(UTP_PORT4, PROTOCOL_MLDv1, IGMP_ACTION_FORWARD)",
    "rtk_igmp_protocol_set(EXT_PORT1, PROTOCOL_IGMPv1, IGMP_ACTION_FORWARD)",
    "rtk_igmp_protocol_set(EXT_PORT1, PROTOCOL_IGMPv2, IGMP_ACTION_FORWARD)",
    "rtk_igmp_protocol_set(EXT_PORT1, PROTOCOL_MLDv1, IGMP_ACTION_FORWARD)",
    "rtk_igmp_protocol_set(UTP_PORT0, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC)",
    "rtk_igmp_protocol_set(UTP_PORT1, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC)",
    "rtk_igmp_protocol_set(UTP_PORT2, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC)",
    "rtk_igmp_protocol_set(UTP_PORT3, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC)",
    "rtk_igmp_protocol_set(EXT_PORT0, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC)",
):
    assert protocol_call in igmp_step
assert "rtk_leaky_vlan_set(LEAKY_IPMULTICAST, ENABLED)" in igmp_step
assert "rtk_l2_ipMcastForwardRouterPort_set(DISABLED)" in igmp_step
igmp_entry = function_body(hal, "int rtk_hal_enable_igmpsnoop(struct ra_switch_ioctl_data *data)")
assert "step_count = context.enable ? 15U : 7U;" in igmp_entry
assert "return status;" in igmp_entry
disable_igmp = function_body(hal, "int rtk_hal_disable_igmpsnoop(void)")
assert "status = rtk_igmp_state_set(DISABLED);" in disable_igmp
assert "return status;" in disable_igmp
trunk_step = function_body(hal, "rtl8367c_trunk_apply_step(void *context")
assert "return rtk_trunk_port_set(TRUNK_GROUP0, member);" in trunk_step
assert "return rtk_trunk_distributionAlgorithm_set(RTK_WHOLE_SYSTEM, 0x7F);" in trunk_step
trunk_entry = function_body(hal, "int rtk_hal_set_port_trunk(struct ra_switch_ioctl_data *data)")
assert "rtl8367c_apply_steps_status(" in trunk_entry
assert "return status;" in trunk_entry
for name in ("rtk_hal_enable_igmpsnoop", "rtk_hal_disable_igmpsnoop", "rtk_hal_set_port_trunk"):
    assert re.search(r"int\s+" + name + r"\s*\(", hal_header)
for command, function in (
    ("SW_IOCTL_ENABLE_IGMPSNOOP", "rtk_hal_enable_igmpsnoop"),
    ("SW_IOCTL_DISABLE_IGMPSNOOP", "rtk_hal_disable_igmpsnoop"),
    ("SW_IOCTL_SET_PORT_TRUNK", "rtk_hal_set_port_trunk"),
):
    position = ioctl.index("case " + command + ":")
    assert re.search(r"ret\s*=\s*" + function + r"\s*\(", ioctl[position:])
assert "for (step = 0; step < step_count; ++step)" in steps_policy
assert "if (status != 0)" in steps_policy and "return status;" in steps_policy
for token in (
    "test_success_runs_all_steps_in_order();",
    "test_first_failure_stops_before_later_writes();",
    "test_middle_failure_preserves_exact_status_and_stops();",
    "test_last_failure_is_not_masked();",
    "test_empty_sequence_and_missing_callback();",
    "RTL8367C ordered hardware status policy: PASS",
):
    assert token in steps_test, token

# MIB reads must never print stale/uninitialized counters or clear them after a partial dump.
mib_type = function_body(hal, "int rtk_dump_mib_type(rtk_stat_port_type_t cntr_idx)")
assert mib_type.count("status = rtk_stat_port_get(port, cntr_idx, &Cntr);") == 2
assert mib_type.count("if (status != RT_ERR_OK)") == 2
assert mib_type.count("return status;") == 2
assert mib_type.index("if (status != RT_ERR_OK)") < mib_type.index("printk(\"%8llu\", Cntr)")
full_mib = function_body(hal, "int rtk_hal_dump_full_mib(void)")
assert full_mib.count("status = rtk_stat_port_get(port, cntr_idx, &Cntr);") == 2
assert full_mib.count("if (status != RT_ERR_OK) {") == 2
assert full_mib.index("return status;") < full_mib.index("printk(\"%8llu \", Cntr)")
assert full_mib.index("rtk_stat_global_reset()") > full_mib.rindex("rtk_stat_port_get(")
assert "status = rtk_stat_global_reset();" in full_mib
summary_mib = function_body(hal, "int rtk_hal_dump_mib(void)")
assert len(re.findall(r"status\s*=\s*rtk_dump_mib_type\(", summary_mib)) == 14
assert summary_mib.count("if (status != RT_ERR_OK) return status;") == 14
assert summary_mib.index("rtk_stat_global_reset()") > summary_mib.rindex("rtk_dump_mib_type(")
assert "status = rtk_stat_global_reset();" in summary_mib
assert "int rtk_hal_dump_mib(void);" in hal_header
assert "int rtk_hal_dump_mib(void);" in ra_dbg_header
assert "void rtk_hal_dump_mib(void);" not in ra_dbg_header
assert "int rtk_hal_dump_full_mib(void);" in hal_header
dump_mib_ioctl = ioctl.index("case SW_IOCTL_DUMP_MIB:")
assert re.search(r"ret\s*=\s*rtk_hal_dump_full_mib\(\)\s*;", ioctl[dump_mib_ioctl:])

# LUT enumeration treats only the documented no-entry sentinel as normal completion.
dump_table = function_body(hal, "int rtk_hal_dump_table(void)")
unicast_read = dump_table.index("status = rtk_l2_addr_next_get(")
unicast_end = dump_table.index("if (status == RT_ERR_L2_ENTRY_NOTFOUND)", unicast_read)
unicast_error = dump_table.index("if (status != RT_ERR_OK)", unicast_end)
unicast_print = dump_table.index("printk(\"%03x   \", l2_data.address)", unicast_error)
assert unicast_read < unicast_end < unicast_error < unicast_print
assert "return status;" in dump_table[unicast_error:unicast_print]
multicast_read = dump_table.index("status = rtk_l2_ipMcastAddr_next_get(")
multicast_end = dump_table.index("if (status == RT_ERR_L2_ENTRY_NOTFOUND)", multicast_read)
multicast_error = dump_table.index("if (status != RT_ERR_OK)", multicast_end)
multicast_print = dump_table.index("printk(\"%03x   \", ipMcastAddr.address)", multicast_error)
assert multicast_read < multicast_end < multicast_error < multicast_print
assert "return RT_ERR_OK;" in dump_table
assert "int rtk_hal_dump_table(void);" in hal_header
dump_table_ioctl = ioctl.index("case SW_IOCTL_DUMP_TABLE:")
assert re.search(r"ret\s*=\s*rtk_hal_dump_table\(\)\s*;", ioctl[dump_table_ioctl:])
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

# The VLAN bridge mode, isolation and every rule must come from one
# transaction generation, and the transaction must be closed before PHY writes.
vlan_snapshot = function_body(lan_rc, "lan_switch_vlan_nvram_snapshot(")
vlan_snapshot_compact = "".join(vlan_snapshot.split())
snapshot_begin = vlan_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
bridge_read = vlan_snapshot_compact.index("lan_wan_bridge_mode_snapshot_status(&transaction,bridge_mode)")
isolation_read = vlan_snapshot_compact.index("lan_wan_bridge_iso_mode_snapshot_status(&transaction,*bridge_mode,bwan_isolation)")
filter_read = vlan_snapshot_compact.index('rc_wan_nvram_copy_value(lan_dhcp_snapshot_get,&transaction,"vlan_filter",vlan_filter_text,sizeof(vlan_filter_text))')
filter_validate = vlan_snapshot_compact.index("rc_bridge_init_vlan_filter_value_status(status,vlan_filter_text,is_vlan_filter)")
snapshot_end = vlan_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert snapshot_begin < bridge_read < isolation_read < filter_read < filter_validate < snapshot_end
assert 'lan_nvram_snapshot_match_status(&transaction,"vlan_filter","1",is_vlan_filter)' not in vlan_snapshot_compact
assert "lan_nvram_get_int_before_vlan_apply(" not in vlan_snapshot
assert "lan_nvram_get_int_status(" not in vlan_snapshot
assert "lan_nvram_get_match_status(" not in vlan_snapshot
assert 'if(*is_vlan_filter){' in vlan_snapshot_compact
for key in (
    "vlan_vid_cpu", "vlan_vid_iptv", "vlan_vid_lan1", "vlan_vid_lan2",
    "vlan_vid_lan3", "vlan_vid_lan4", "vlan_pri_cpu", "vlan_pri_iptv",
    "vlan_pri_lan1", "vlan_pri_lan2", "vlan_pri_lan3", "vlan_pri_lan4",
    "vlan_tag_lan1", "vlan_tag_lan2", "vlan_tag_lan3", "vlan_tag_lan4",
):
    assert '"' + key + '"' in vlan_snapshot

# The boolean selector must use its checked value-copy and canonical policy;
# the policy suite is the owner of empty/0/1 and malformed-value coverage.
assert "rc_bridge_init_vlan_filter_value_status" in bridge_policy
assert "rc_bridge_init_vlan_filter_value_status(" in vlan_snapshot
for token in (
    "test_vlan_filter_selector_rejects_noncanonical_values();",
    'rc_bridge_init_vlan_filter_value_status(0, "", &enabled) == 0',
    'rc_bridge_init_vlan_filter_value_status(0, "0", &enabled) == 0',
    'rc_bridge_init_vlan_filter_value_status(0, "1", &enabled) == 0',
    'rc_bridge_init_vlan_filter_value_status(0, "2", &enabled) == EINVAL',
    'rc_bridge_init_vlan_filter_value_status(0, "01", &enabled) == EINVAL',
):
    assert token in bridge_test, token

vlan_wrapper = function_body(lan_rc, "switch_config_vlan(int first_call)")
vlan_wrapper_compact = "".join(vlan_wrapper.split())
assert "return switch_config_vlan_internal(first_call,NULL);" in vlan_wrapper_compact

result_wrapper = function_body(
    lan_rc, "switch_config_vlan_with_result(int first_call, int *bridge_mode_out)"
)
result_wrapper_compact = "".join(result_wrapper.split())
assert "return switch_config_vlan_internal(first_call,bridge_mode_out);" in result_wrapper_compact

# The public entry points delegate to the shared implementation; inspect the
# internal function because it owns the snapshot and hardware-apply sequence.
vlan_entry = function_body(
    lan_rc, "switch_config_vlan_internal(int first_call, int *bridge_mode_out)"
)
vlan_entry_compact = "".join(vlan_entry.split())
config_snapshot = vlan_entry_compact.index("lan_switch_vlan_nvram_snapshot(")
hardware_apply = vlan_entry_compact.index("rc_bridge_vlan_topology_apply(")
assert config_snapshot < hardware_apply
assert "lan_nvram_get_int_before_vlan_apply(" not in vlan_entry
assert "lan_wan_bridge_mode_status(" not in vlan_entry
assert "lan_wan_bridge_iso_mode_status(" not in vlan_entry
assert "lan_nvram_get_int_status(" not in vlan_entry_compact[:hardware_apply]

assert workflow.count('"trunk/user/rc/src/net_lan.c"') >= 2
# The WAN and LAN speed/flow selectors must be read under one lock
# before the first PHY configuration operation.
link_snapshot = function_body(lan_rc, "lan_switch_link_nvram_snapshot(")
link_snapshot_compact = "".join(link_snapshot.split())
link_begin = link_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
wan_link = link_snapshot_compact.index('"ether_link_wan"')
wan_flow = link_snapshot_compact.index('"ether_flow_wan"')
lan_link_template = link_snapshot_compact.index('"ether_link_lan%d"')
lan_flow_template = link_snapshot_compact.index('"ether_flow_lan%d"')
link_end = link_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert link_begin < wan_link < wan_flow < lan_link_template < lan_flow_template < link_end
assert "nvram_get_checked(" not in link_snapshot
assert "lan_nvram_get_link_option_status(" not in link_snapshot

link_entry = function_body(lan_rc, "switch_config_link(void)")
link_entry_compact = "".join(link_entry.split())
link_snapshot_call = link_entry_compact.index("lan_switch_link_nvram_snapshot(link_modes,flow_modes)")
first_phy_write = link_entry_compact.index("phy_set_link_port(")
assert link_snapshot_call < first_phy_write
assert "lan_nvram_get_link_option_status(" not in link_entry

print("RTL8367C VLAN apply status source contract: PASS")
