#include <assert.h>
#include <stdio.h>

#include "../raeth_qdma_tx_queue_policy.h"

static void test_gmac1_queue_mapping(void)
{
	unsigned int index = 99;

	assert(raeth_qdma_tx_ring_index(1, 0, 4, 4, 8, &index) == 0);
	assert(index == 0);
	assert(raeth_qdma_tx_ring_index(1, 3, 4, 4, 8, &index) == 0);
	assert(index == 3);
	assert(raeth_qdma_tx_ring_index(1, 4, 4, 4, 8, &index) != 0);
}

static void test_gmac2_queue_mapping(void)
{
	unsigned int index = 99;

	assert(raeth_qdma_tx_ring_index(2, 0, 4, 4, 8, &index) == 0);
	assert(index == 4);
	assert(raeth_qdma_tx_ring_index(2, 3, 4, 4, 8, &index) == 0);
	assert(index == 7);
	assert(raeth_qdma_tx_ring_index(2, 4, 4, 4, 8, &index) != 0);
	assert(raeth_qdma_tx_ring_index(2, 4, 4, 5, 8, &index) != 0);
}

static void test_invalid_interface_and_total_bounds(void)
{
	unsigned int index = 99;

	assert(raeth_qdma_tx_ring_index(0, 0, 4, 4, 8, &index) != 0);
	assert(raeth_qdma_tx_ring_index(3, 0, 4, 4, 8, &index) != 0);
	assert(raeth_qdma_tx_ring_index(1, 0, 4, 4, 0, &index) != 0);
	assert(raeth_qdma_tx_ring_index(1, 0, 4, 4, 3, &index) != 0);
	assert(index == 99);
	assert(raeth_qdma_tx_ring_index(2, 0, 4, 4, 4, &index) != 0);
	assert(index == 99);
	assert(raeth_qdma_tx_ring_index(2, 0, 0, 4, 4, &index) == 0);
	assert(index == 0);
	assert(raeth_qdma_tx_ring_index(1, 0, 4, 4, 8, NULL) != 0);
	assert(index == 0);
}

int main(void)
{
	test_gmac1_queue_mapping();
	test_gmac2_queue_mapping();
	test_invalid_interface_and_total_bounds();
	puts("RAETH QDMA TX queue mapping bounds: PASS");
	return 0;
}
