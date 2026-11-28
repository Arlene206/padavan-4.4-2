#include <assert.h>
#include <stdio.h>

#include "../raeth_qdma_tx_map_rollback_policy.h"

static void test_zero_length_linear_head(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(0, 0) == 1);
	assert(raeth_qdma_tx_rollback_allocated_count(0, 1) == 2);
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(0, 0, 1));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(1, 0, 1));
}

static void test_single_linear_descriptor(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(1, 0) == 1);
	assert(raeth_qdma_tx_rollback_allocated_count(1, 1) == 2);
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(0, 1, 1));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(1, 1, 1));
}

static void test_multiple_linear_descriptors(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(2, 0) == 2);
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(0, 2, 1));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(1, 2, 1));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(2, 2, 1));
}

static void test_partial_fragment_failure(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(2, 2) == 4);
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(0, 2, 2));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(1, 2, 2));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(2, 2, 2));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(3, 2, 2));
}

static void test_multiple_fragment_chunks(void)
{
	assert(raeth_qdma_tx_rollback_allocated_count(1, 4) == 5);
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(0, 1, 4));
	assert(raeth_qdma_tx_rollback_entry_has_page_mapping(3, 1, 4));
	assert(!raeth_qdma_tx_rollback_entry_has_page_mapping(4, 1, 4));
}

int main(void)
{
	test_zero_length_linear_head();
	test_single_linear_descriptor();
	test_multiple_linear_descriptors();
	test_partial_fragment_failure();
	test_multiple_fragment_chunks();
	puts("RAETH QDMA TSO DMA-map rollback policy: PASS");
	return 0;
}
