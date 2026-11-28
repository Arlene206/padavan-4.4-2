#include <assert.h>
#include <stdio.h>

#include "../raeth_qdma_tx_map_rollback_policy.h"

static void test_first_page_map_failure(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(0, 0) == 1);
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(0, 0, 0));
}

static void test_linear_descriptors_then_first_page_failure(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(2, 0) == 3);
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(0, 2, 0));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(1, 2, 0));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(2, 2, 0));
}

static void test_partial_fragment_failure(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(2, 2) == 5);
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(0, 2, 2));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(1, 2, 2));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(2, 2, 2));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(3, 2, 2));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(4, 2, 2));
}

static void test_multiple_fragment_chunks(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(1, 4) == 6);
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(0, 1, 4));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(1, 1, 4));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(4, 1, 4));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(5, 1, 4));
}

int main(void)
{
	test_first_page_map_failure();
	test_linear_descriptors_then_first_page_failure();
	test_partial_fragment_failure();
	test_multiple_fragment_chunks();
	puts("RAETH QDMA TSO DMA-map rollback policy: PASS");
	return 0;
}
