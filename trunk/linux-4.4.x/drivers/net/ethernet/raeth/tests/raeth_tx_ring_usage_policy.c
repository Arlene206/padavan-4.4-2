#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../raeth_tx_ring_usage_policy.h"

static void test_equal_indices_distinguish_empty_and_full(void)
{
	unsigned long usage = 999UL;

	assert(raeth_tx_ring_usage(5UL, 5UL, 100UL, 1, &usage) == 0);
	assert(usage == 0UL);
	assert(raeth_tx_ring_usage(5UL, 5UL, 100UL, 0, &usage) == 0);
	assert(usage == 100UL);
}

static void test_linear_and_wrapped_indices_for_non_power_of_two_ring(void)
{
	unsigned long usage = 999UL;

	assert(raeth_tx_ring_usage(98UL, 2UL, 100UL, 1, &usage) == 0);
	assert(usage == 96UL);
	assert(raeth_tx_ring_usage(2UL, 98UL, 100UL, 0, &usage) == 0);
	assert(usage == 4UL);
	assert(raeth_tx_ring_usage(0UL, 99UL, 100UL, 0, &usage) == 0);
	assert(usage == 1UL);
	assert(raeth_tx_ring_usage(99UL, 0UL, 100UL, 0, &usage) == 0);
	assert(usage == 99UL);
}

static void test_invalid_counts_indices_and_outputs_are_rejected(void)
{
	unsigned long usage = 77UL;

	assert(raeth_tx_ring_usage(0UL, 0UL, 0UL, 1, &usage) == -EINVAL);
	assert(usage == 77UL);
	assert(raeth_tx_ring_usage(100UL, 0UL, 100UL, 1, &usage) == -EINVAL);
	assert(usage == 77UL);
	assert(raeth_tx_ring_usage(0UL, 100UL, 100UL, 1, &usage) == -EINVAL);
	assert(usage == 77UL);
	assert(raeth_tx_ring_usage(0UL, 0UL, 100UL, 1, NULL) == -EINVAL);
	assert(usage == 77UL);
}

int main(void)
{
	test_equal_indices_distinguish_empty_and_full();
	test_linear_and_wrapped_indices_for_non_power_of_two_ring();
	test_invalid_counts_indices_and_outputs_are_rejected();
	puts("RAETH TX ring usage, wrap and hardware-index validation: PASS");
	return 0;
}
