#include <assert.h>
#include <stdio.h>

#include "../raeth_lro_stats_policy.h"

static void test_empty_and_reset_statistics_are_safe(void)
{
	assert(raeth_lro_average_aggregation(0, 0) == 0);
	assert(raeth_lro_average_aggregation(19, 0) == 0);
}

static void test_positive_flush_count_preserves_integer_average(void)
{
	assert(raeth_lro_average_aggregation(30, 5) == 6);
	assert(raeth_lro_average_aggregation(31, 5) == 6);
	assert(raeth_lro_average_aggregation(4, 8) == 0);
}

static void test_invalid_negative_flush_count_is_safe(void)
{
	assert(raeth_lro_average_aggregation(19, -1) == 0);
}

int main(void)
{
	test_empty_and_reset_statistics_are_safe();
	test_positive_flush_count_preserves_integer_average();
	test_invalid_negative_flush_count_is_safe();
	puts("RAETH software-LRO zero-flush statistics policy: PASS");
	return 0;
}
