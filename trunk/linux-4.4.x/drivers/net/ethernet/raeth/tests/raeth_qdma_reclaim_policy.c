#include <assert.h>
#include <stdio.h>

#include "../raeth_qdma_reclaim_policy.h"

static void test_descriptor_address_decode(void)
{
	unsigned int index = 99;
	unsigned long long base = 0x10000000ULL;

	assert(raeth_qdma_txd_address_to_index(base, base, 8, 32, &index) == 0);
	assert(index == 0);
	assert(raeth_qdma_txd_address_to_index(base + 7ULL * 32ULL,
					       base, 8, 32, &index) == 0);
	assert(index == 7);
	assert(raeth_qdma_txd_address_to_index(base - 1ULL,
					       base, 8, 32, &index) != 0);
	assert(raeth_qdma_txd_address_to_index(base + 1ULL,
					       base, 8, 32, &index) != 0);
	assert(raeth_qdma_txd_address_to_index(base + 8ULL * 32ULL,
					       base, 8, 32, &index) != 0);
	assert(raeth_qdma_txd_address_to_index(base, base, 0, 32, &index) != 0);
	assert(raeth_qdma_txd_address_to_index(base, base, 8, 0, &index) != 0);
	assert(raeth_qdma_txd_address_to_index(base, base, 8, 32, NULL) != 0);
	assert(index == 7);
}

static void test_reclaim_walk_bounds(void)
{
	unsigned int visited = 0;

	assert(raeth_qdma_reclaim_walk_step(0, 4, &visited) == 0);
	assert(raeth_qdma_reclaim_walk_step(2, 4, &visited) == 0);
	assert(visited == 2);
	assert(raeth_qdma_reclaim_walk_step(3, 4, &visited) == 0);
	assert(visited == 3);

	visited = 0;
	assert(raeth_qdma_reclaim_walk_step(1, 2, &visited) == 0);
	assert(raeth_qdma_reclaim_walk_step(0, 2, &visited) == 0);
	/* A cycle that never reaches the hardware release cursor is bounded. */
	assert(raeth_qdma_reclaim_walk_step(1, 2, &visited) != 0);

	visited = 0;
	assert(raeth_qdma_reclaim_walk_step(4, 4, &visited) != 0);
	assert(raeth_qdma_reclaim_walk_step(0, 0, &visited) != 0);
	assert(raeth_qdma_reclaim_walk_step(0, 4, NULL) != 0);
}

int main(void)
{
	test_descriptor_address_decode();
	test_reclaim_walk_bounds();
	puts("RAETH QDMA descriptor reclaim bounds: PASS");
	return 0;
}
