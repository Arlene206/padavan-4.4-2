#include <assert.h>
#include <stdio.h>

#include "../switch_mtk_esw_vlan_policy.h"

#define VALID_PORT_MASK 0xC03FU
#define RULE_COUNT 6U

static void
test_vlan_entry_arguments_reject_truncation(void)
{
	assert(switch_mtk_esw_vlan_entry_args_are_valid(
		0, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(switch_mtk_esw_vlan_entry_args_are_valid(
		4094, 0xC003U, 0x4001U, 7, VALID_PORT_MASK));

	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		-1, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		4095, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		4096, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		1, 0x03U, 0x01U, -1, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		1, 0x03U, 0x01U, 8, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		1, 0x10003U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		1, 0x03U, 0x41U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_entry_args_are_valid(
		1, 0x01U, 0x03U, 0, VALID_PORT_MASK));
}

static void
test_port_vid_arguments_reject_truncation(void)
{
	assert(switch_mtk_esw_vlan_port_vid_args_are_valid(
		0, 0, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(switch_mtk_esw_vlan_port_vid_args_are_valid(
		4094, 7, 0xC003U, 0x4001U, 7, VALID_PORT_MASK));

	assert(!switch_mtk_esw_vlan_port_vid_args_are_valid(
		1, -1, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_port_vid_args_are_valid(
		1, 8, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_port_vid_args_are_valid(
		1, 256, 0x03U, 0x01U, 0, VALID_PORT_MASK));
	assert(!switch_mtk_esw_vlan_port_vid_args_are_valid(
		1, 0, 0x03U, 0x01U, -256, VALID_PORT_MASK));
}

static void
test_vlan_rule_arguments_reject_truncation(void)
{
	assert(switch_mtk_esw_vlan_rule_args_are_valid(0U, 0, 0, 0, RULE_COUNT));
	assert(switch_mtk_esw_vlan_rule_args_are_valid(5U, 4094, 7, 1, RULE_COUNT));

	assert(!switch_mtk_esw_vlan_rule_args_are_valid(6U, 1, 0, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, -1, 0, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 4095, 0, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 65536, 0, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 1, -1, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 1, 8, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 1, 256, 0, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 1, 0, -256, RULE_COUNT));
	assert(!switch_mtk_esw_vlan_rule_args_are_valid(0U, 1, 0, 2, RULE_COUNT));
}

int
main(void)
{
	test_vlan_entry_arguments_reject_truncation();
	test_port_vid_arguments_reject_truncation();
	test_vlan_rule_arguments_reject_truncation();
	puts("MTK ESW VLAN userland argument validation: PASS");
	return 0;
}
