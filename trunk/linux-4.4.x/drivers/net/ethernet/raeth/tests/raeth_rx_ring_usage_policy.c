#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../raeth_rx_ring_usage_policy.h"

static void test_equal_indices_distinguish_empty_and_full(void)
{
	unsigned long usage = 999UL;

	assert(raeth_rx_ring_usage(5UL, 5UL, 128UL, 0, &usage) == 0);
	assert(usage == 0UL);
	assert(raeth_rx_ring_usage(5UL, 5UL, 128UL, 1, &usage) == 0);
	assert(usage == 128UL);
}

static void test_wrapped_and_linear_indices(void)
{
	unsigned long usage = 999UL;

	assert(raeth_rx_ring_usage(3UL, 8UL, 128UL, 0, &usage) == 0);
	assert(usage == 4UL);
	assert(raeth_rx_ring_usage(120UL, 3UL, 128UL, 0, &usage) == 0);
	assert(usage == 10UL);
	assert(raeth_rx_ring_usage(0UL, 127UL, 128UL, 0, &usage) == 0);
	assert(usage == 126UL);
}

static void test_invalid_counts_indices_and_outputs_are_rejected(void)
{
	unsigned long usage = 77UL;

	assert(raeth_rx_ring_usage(0UL, 0UL, 0UL, 0, &usage) == -EINVAL);
	assert(usage == 77UL);
	assert(raeth_rx_ring_usage(128UL, 0UL, 128UL, 0, &usage) == -EINVAL);
	assert(usage == 77UL);
	assert(raeth_rx_ring_usage(0UL, 128UL, 128UL, 0, &usage) == -EINVAL);
	assert(usage == 77UL);
	assert(raeth_rx_ring_usage(0UL, 0UL, 128UL, 0, NULL) == -EINVAL);
	assert(usage == 77UL);
}

int main(void)
{
	test_equal_indices_distinguish_empty_and_full();
	test_wrapped_and_linear_indices();
	test_invalid_counts_indices_and_outputs_are_rejected();
	puts("RAETH RX ring usage and equal-index state policy: PASS");
	return 0;
}
