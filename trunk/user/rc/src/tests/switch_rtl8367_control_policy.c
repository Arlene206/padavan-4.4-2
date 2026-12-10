#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "../switch_rtl8367_control_policy.h"

static void
test_binary_selectors_accept_only_zero_and_one(void)
{
	assert(switch_rtl8367_boolean_selector_is_valid(0U));
	assert(switch_rtl8367_boolean_selector_is_valid(1U));
	assert(!switch_rtl8367_boolean_selector_is_valid(2U));
	assert(!switch_rtl8367_boolean_selector_is_valid(255U));
	assert(!switch_rtl8367_boolean_selector_is_valid(UINT_MAX));
}

static void
test_led_action_modes_match_cli_range(void)
{
	assert(switch_rtl8367_led_action_mode_is_valid(0U));
	assert(switch_rtl8367_led_action_mode_is_valid(11U));
	assert(!switch_rtl8367_led_action_mode_is_valid(12U));
	assert(!switch_rtl8367_led_action_mode_is_valid(255U));
	assert(!switch_rtl8367_led_action_mode_is_valid(UINT_MAX));
}

static void
test_storm_rate_preserves_multi_valued_kernel_range(void)
{
	assert(switch_rtl8367_storm_rate_is_valid(0U));
	assert(switch_rtl8367_storm_rate_is_valid(1U));
	assert(switch_rtl8367_storm_rate_is_valid(1024U));
	assert(!switch_rtl8367_storm_rate_is_valid(1025U));
	assert(!switch_rtl8367_storm_rate_is_valid(65535U));
	assert(!switch_rtl8367_storm_rate_is_valid(UINT_MAX));
}

static void
test_bridge_mode_and_isolation_ranges(void)
{
	assert(switch_rtl8367_bridge_mode_args_are_valid(0U, 0));
	assert(switch_rtl8367_bridge_mode_args_are_valid(8U, 3));
	assert(!switch_rtl8367_bridge_mode_args_are_valid(9U, 0));
	assert(!switch_rtl8367_bridge_mode_args_are_valid(UINT_MAX, 0));
	assert(!switch_rtl8367_bridge_mode_args_are_valid(0U, -1));
	assert(!switch_rtl8367_bridge_mode_args_are_valid(0U, 4));
}

int
main(void)
{
	test_binary_selectors_accept_only_zero_and_one();
	test_led_action_modes_match_cli_range();
	test_storm_rate_preserves_multi_valued_kernel_range();
	test_bridge_mode_and_isolation_ranges();
	puts("RTL8367 binary control selectors reject non-boolean values: PASS");
	return 0;
}
