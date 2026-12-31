#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "../switch_rtl8367_vlan_policy.h"

static void
test_vlan_port_masks_match_rtl8367_userland_port_space(void)
{
	assert(switch_rtl8367_vlan_port_masks_are_valid(0x00U, 0x00U));
	assert(switch_rtl8367_vlan_port_masks_are_valid(0x3FFFU, 0x3FFFU));
	assert(switch_rtl8367_vlan_port_masks_are_valid(0x2001U, 0x01U));
	assert(!switch_rtl8367_vlan_port_masks_are_valid(0x4000U, 0x00U));
	assert(!switch_rtl8367_vlan_port_masks_are_valid(0x01U, 0x4000U));
	assert(!switch_rtl8367_vlan_port_masks_are_valid(0x01U, 0x02U));
}

static void
test_vlan_entry_rejects_truncating_vid_fid_and_masks(void)
{
	assert(switch_rtl8367_vlan_entry_args_are_valid(0, 0x3FFFU, 0x200FU, 0));
	assert(switch_rtl8367_vlan_entry_args_are_valid(4094, 0x2001U, 0x01U, 15));

	assert(!switch_rtl8367_vlan_entry_args_are_valid(-1, 0x01U, 0x01U, 0));
	assert(!switch_rtl8367_vlan_entry_args_are_valid(4095, 0x01U, 0x01U, 0));
	assert(!switch_rtl8367_vlan_entry_args_are_valid(4096, 0x01U, 0x01U, 0));
	assert(!switch_rtl8367_vlan_entry_args_are_valid(1, 0x01U, 0x01U, -1));
	assert(!switch_rtl8367_vlan_entry_args_are_valid(1, 0x01U, 0x01U, 16));
	assert(!switch_rtl8367_vlan_entry_args_are_valid(1, 0x4001U, 0x01U, 0));
	assert(!switch_rtl8367_vlan_entry_args_are_valid(1, 0x03U, 0x05U, 0));
}

static void
test_port_vid_priority_boundary(void)
{
	assert(switch_rtl8367_vlan_port_vid_args_are_valid(0, 0, 0x3FFFU, 0x200FU, 0));
	assert(switch_rtl8367_vlan_port_vid_args_are_valid(4094, 7, 0x2001U, 0x01U, 15));
	assert(!switch_rtl8367_vlan_port_vid_args_are_valid(1, -1, 0x01U, 0x01U, 0));
	assert(!switch_rtl8367_vlan_port_vid_args_are_valid(1, 8, 0x01U, 0x01U, 0));
	assert(!switch_rtl8367_vlan_port_vid_args_are_valid(1, 256, 0x01U, 0x01U, 0));
}

static void
test_vlan_accept_mode_rejects_invalid_selector_and_port_bits(void)
{
	assert(switch_rtl8367_vlan_accept_args_are_valid(0, 0x0000U));
	assert(switch_rtl8367_vlan_accept_args_are_valid(1, 0x00FFU));
	assert(switch_rtl8367_vlan_accept_args_are_valid(2, 0x3FFFU));
	assert(!switch_rtl8367_vlan_accept_args_are_valid(-1, 0x0001U));
	assert(!switch_rtl8367_vlan_accept_args_are_valid(3, 0x0001U));
	assert(!switch_rtl8367_vlan_accept_args_are_valid(258, 0x0001U));
	assert(!switch_rtl8367_vlan_accept_args_are_valid(0, 0x4000U));
	assert(!switch_rtl8367_vlan_accept_args_are_valid(0, 0xFFFFFFFFU));
}

static void
test_vlan_rule_id_enforces_the_six_uapi_rules(void)
{
	assert(switch_rtl8367_vlan_rule_id_is_valid(0U));
	assert(switch_rtl8367_vlan_rule_id_is_valid(5U));
	assert(!switch_rtl8367_vlan_rule_id_is_valid(6U));
	assert(!switch_rtl8367_vlan_rule_id_is_valid(255U));
	assert(!switch_rtl8367_vlan_rule_id_is_valid(UINT_MAX));
}

static void
test_vlan_rule_rejects_reserved_vid_and_truncated_fields(void)
{
	assert(switch_rtl8367_vlan_rule_args_are_valid(0, 0, 0));
	assert(switch_rtl8367_vlan_rule_args_are_valid(4094, 7, 1));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(-1, 0, 0));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(4095, 0, 0));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(65536, 0, 0));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(1, -1, 0));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(1, 8, 0));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(1, 256, 0));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(1, 0, -1));
	assert(!switch_rtl8367_vlan_rule_args_are_valid(1, 0, 2));
}

int
main(void)
{
	test_vlan_port_masks_match_rtl8367_userland_port_space();
	test_vlan_entry_rejects_truncating_vid_fid_and_masks();
	test_port_vid_priority_boundary();
	test_vlan_accept_mode_rejects_invalid_selector_and_port_bits();
	test_vlan_rule_id_enforces_the_six_uapi_rules();
	test_vlan_rule_rejects_reserved_vid_and_truncated_fields();
	puts("RTL8367 VLAN argument validation before ioctl packing: PASS");
	return 0;
}
