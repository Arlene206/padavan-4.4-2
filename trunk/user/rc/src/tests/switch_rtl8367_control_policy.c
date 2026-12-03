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

int
main(void)
{
	test_binary_selectors_accept_only_zero_and_one();
	puts("RTL8367 binary control selectors reject non-boolean values: PASS");
	return 0;
}
