#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "../storm_rate_policy.h"

static void
test_documented_rates_are_accepted(void)
{
	assert(mtk_esw_storm_rate_is_valid(0U));
	assert(mtk_esw_storm_rate_is_valid(1U));
	assert(mtk_esw_storm_rate_is_valid(255U));
	assert(mtk_esw_storm_rate_is_valid(256U));
	assert(mtk_esw_storm_rate_is_valid(1000U));
}

static void
test_out_of_range_rates_are_rejected(void)
{
	assert(!mtk_esw_storm_rate_is_valid(1001U));
	assert(!mtk_esw_storm_rate_is_valid(1020U));
	assert(!mtk_esw_storm_rate_is_valid(1023U));
	assert(!mtk_esw_storm_rate_is_valid(1024U));
	assert(!mtk_esw_storm_rate_is_valid(UINT_MAX));
}

int
main(void)
{
	test_documented_rates_are_accepted();
	test_out_of_range_rates_are_rejected();
	puts("MTK ESW broadcast storm-rate boundary policy: PASS");
	return 0;
}
