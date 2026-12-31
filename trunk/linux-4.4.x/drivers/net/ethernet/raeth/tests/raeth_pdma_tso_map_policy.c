#include <assert.h>
#include <stdio.h>

#include "../raeth_pdma_tso_map_policy.h"
#include "../raeth_pdma_tx_wait_policy.h"

static void test_pdma_tso_two_segments_per_descriptor(void)
{
	unsigned int descriptor = 99U;
	unsigned int slot = 99U;

	assert(raeth_pdma_tso_segment_location(0U, 0U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 0U && slot == 0U);
	assert(raeth_pdma_tso_segment_location(0U, 1U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 0U && slot == 1U);
	assert(raeth_pdma_tso_segment_location(0U, 2U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 1U && slot == 0U);
	assert(raeth_pdma_tso_segment_location(0U, 3U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 1U && slot == 1U);
}

static void test_pdma_tso_ring_wraparound(void)
{
	unsigned int descriptor = 99U;
	unsigned int slot = 99U;

	assert(raeth_pdma_tso_segment_location(3U, 1U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 3U && slot == 1U);
	assert(raeth_pdma_tso_segment_location(3U, 2U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 0U && slot == 0U);
	assert(raeth_pdma_tso_segment_location(3U, 5U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 1U && slot == 1U);
	assert(raeth_pdma_tso_segment_location(3U, 8U, 4U,
					       &descriptor, &slot) == 0);
	assert(descriptor == 3U && slot == 0U);
}

static void test_pdma_tso_invalid_arguments(void)
{
	unsigned int descriptor = 17U;
	unsigned int slot = 23U;

	assert(raeth_pdma_tso_segment_location(0U, 0U, 0U,
					       &descriptor, &slot) == -1);
	assert(raeth_pdma_tso_segment_location(4U, 0U, 4U,
					       &descriptor, &slot) == -1);
	assert(raeth_pdma_tso_segment_location(0U, 0U, 4U,
					       0, &slot) == -1);
	assert(raeth_pdma_tso_segment_location(0U, 0U, 4U,
					       &descriptor, 0) == -1);
	assert(descriptor == 17U && slot == 23U);
}

static void test_pdma_tx_wait_limit_is_bounded(void)
{
	assert(raeth_pdma_tx_wait_should_retry(0U));
	assert(raeth_pdma_tx_wait_should_retry(1U));
	assert(raeth_pdma_tx_wait_should_retry(
		RAETH_PDMA_TX_WAIT_POLL_LIMIT - 1U));
	assert(!raeth_pdma_tx_wait_should_retry(
		RAETH_PDMA_TX_WAIT_POLL_LIMIT));
	assert(!raeth_pdma_tx_wait_should_retry(
		RAETH_PDMA_TX_WAIT_POLL_LIMIT + 1U));
	assert(!raeth_pdma_tx_wait_should_retry(~0U));
}

int main(void)
{
	test_pdma_tso_two_segments_per_descriptor();
	test_pdma_tso_ring_wraparound();
	test_pdma_tso_invalid_arguments();
	test_pdma_tx_wait_limit_is_bounded();
	puts("RAETH PDMA TSO map rollback segment indexing: PASS");
	puts("RAETH PDMA TX descriptor wait bound: PASS");
	return 0;
}
