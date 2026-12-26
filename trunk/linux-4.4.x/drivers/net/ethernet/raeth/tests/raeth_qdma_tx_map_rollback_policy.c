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

static void test_page_mapping_record_and_take(void)
{
	struct raeth_qdma_tx_page_mapping mapping = { 0, 0, 0 };
	unsigned long long dma_addr = 0;
	unsigned int length = 0;

	assert(raeth_qdma_tx_page_mapping_record(&mapping, 0x12345678ULL, 16384) == 0);
	assert(mapping.mapped == 1);
	assert(raeth_qdma_tx_page_mapping_record(&mapping, 0xabcdefULL, 64) == -1);
	assert(raeth_qdma_tx_page_mapping_take(&mapping, &dma_addr, &length) == 1);
	assert(dma_addr == 0x12345678ULL);
	assert(length == 16384);
	assert(mapping.mapped == 0);
	assert(mapping.dma_addr == 0);
	assert(mapping.length == 0);
	assert(raeth_qdma_tx_page_mapping_take(&mapping, &dma_addr, &length) == 0);
}

static void test_zero_dma_address_and_slot_reuse(void)
{
	struct raeth_qdma_tx_page_mapping mapping = { 0, 0, 0 };
	unsigned long long dma_addr = 99;
	unsigned int length = 99;

	assert(raeth_qdma_tx_page_mapping_record(&mapping, 0, 1) == 0);
	assert(raeth_qdma_tx_page_mapping_take(&mapping, &dma_addr, &length) == 1);
	assert(dma_addr == 0);
	assert(length == 1);
	assert(raeth_qdma_tx_page_mapping_record(&mapping, 0xfeedULL, 4096) == 0);
	assert(raeth_qdma_tx_page_mapping_take(&mapping, &dma_addr, &length) == 1);
	assert(dma_addr == 0xfeedULL);
	assert(length == 4096);
}

static void test_page_mapping_rejects_invalid_record(void)
{
	struct raeth_qdma_tx_page_mapping mapping = { 0, 0, 0 };
	unsigned long long dma_addr = 0;
	unsigned int length = 0;

	assert(raeth_qdma_tx_page_mapping_record(&mapping, 0x1234ULL, 0) == -1);
	assert(raeth_qdma_tx_page_mapping_take(&mapping, &dma_addr, &length) == 0);
}

int main(void)
{
	test_zero_length_linear_head();
	test_single_linear_descriptor();
	test_multiple_linear_descriptors();
	test_partial_fragment_failure();
	test_multiple_fragment_chunks();
	test_page_mapping_record_and_take();
	test_zero_dma_address_and_slot_reuse();
	test_page_mapping_rejects_invalid_record();
	puts("RAETH QDMA TSO DMA-map rollback policy: PASS");
	return 0;
}
