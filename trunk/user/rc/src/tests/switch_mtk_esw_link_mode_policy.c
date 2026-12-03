#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "../switch_mtk_esw_link_mode_policy.h"

static void
test_link_mode_selector_accepts_all_documented_values(void)
{
	unsigned int speed;

	for (speed = 0U; speed <= 9U; ++speed) {
		assert(switch_mtk_esw_link_mode_args_are_valid(speed, 0U));
		assert(switch_mtk_esw_link_mode_args_are_valid(speed, 1U));
		assert(switch_mtk_esw_link_mode_args_are_valid(speed, 2U));
	}
	assert(switch_mtk_esw_link_mode_args_are_valid(15U, 0U));
	assert(switch_mtk_esw_link_mode_args_are_valid(15U, 1U));
	assert(switch_mtk_esw_link_mode_args_are_valid(15U, 2U));
	assert(switch_link_mode_args_are_valid(9U, 2U));
	assert(switch_link_mode_args_are_valid(15U, 2U));
}

static void
test_link_mode_selector_rejects_truncating_values(void)
{
	unsigned int speed;

	for (speed = 10U; speed <= 14U; ++speed)
		assert(!switch_mtk_esw_link_mode_args_are_valid(speed, 0U));
	assert(!switch_mtk_esw_link_mode_args_are_valid(16U, 0U));
	assert(!switch_mtk_esw_link_mode_args_are_valid(0x01000000U, 0U));
	assert(!switch_mtk_esw_link_mode_args_are_valid(UINT_MAX, 0U));
	assert(!switch_mtk_esw_link_mode_args_are_valid(0U, 3U));
	assert(!switch_mtk_esw_link_mode_args_are_valid(0U, 0x01000000U));
	assert(!switch_mtk_esw_link_mode_args_are_valid(0U, UINT_MAX));
	assert(!switch_link_mode_args_are_valid(10U, 0U));
	assert(!switch_link_mode_args_are_valid(UINT_MAX, 0U));
	assert(!switch_link_mode_args_are_valid(0U, 3U));
	assert(!switch_link_mode_args_are_valid(0U, 0x01000000U));
	assert(!switch_link_mode_args_are_valid(0U, UINT_MAX));
	assert((0x01000000U << 8) == 0U);
}

int
main(void)
{
	test_link_mode_selector_accepts_all_documented_values();
	test_link_mode_selector_rejects_truncating_values();
	puts("MTK ESW link-mode userland argument validation: PASS");
	return 0;
}
