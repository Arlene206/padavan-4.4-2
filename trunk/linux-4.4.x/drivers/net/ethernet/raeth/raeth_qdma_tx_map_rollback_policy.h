#ifndef RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H
#define RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H

struct raeth_qdma_tx_page_mapping {
	unsigned long long dma_addr;
	unsigned int length;
	unsigned int mapped;
};

/* Store the exact DMA API tuple separately from hardware descriptor bitfields.
 * A zero DMA address can be valid; mapped is the sole ownership indicator.
 */
static inline int
raeth_qdma_tx_page_mapping_record(
		struct raeth_qdma_tx_page_mapping *mapping,
		unsigned long long dma_addr, unsigned int length)
{
	if (!mapping || !length || mapping->mapped)
		return -1;

	mapping->dma_addr = dma_addr;
	mapping->length = length;
	mapping->mapped = 1;
	return 0;
}

/* Transfer ownership to the caller and clear the slot to make unmap once-only. */
static inline int
raeth_qdma_tx_page_mapping_take(
		struct raeth_qdma_tx_page_mapping *mapping,
		unsigned long long *dma_addr, unsigned int *length)
{
	if (!mapping || !dma_addr || !length || !mapping->mapped)
		return 0;

	*dma_addr = mapping->dma_addr;
	*length = mapping->length;
	mapping->dma_addr = 0;
	mapping->length = 0;
	mapping->mapped = 0;
	return 1;
}

/* The already-published head descriptor carries the first linear chunk.
 * The popped list therefore contains the remaining linear descriptors,
 * followed by each successful page chunk and the descriptor that failed
 * mapping. A zero-length linear head still starts by popping one descriptor.
 */
static inline unsigned int
raeth_qdma_tx_rollback_allocated_count(unsigned int linear_txd_num,
						       unsigned int mapped_page_txd_num)
{
	return (linear_txd_num ? linear_txd_num : 1U) +
		mapped_page_txd_num;
}

static inline int
raeth_qdma_tx_rollback_entry_has_page_mapping(unsigned int ordinal,
						      unsigned int linear_txd_num,
						      unsigned int mapped_page_txd_num)
{
	unsigned int first_page_ordinal =
		linear_txd_num ? linear_txd_num - 1U : 0U;

	return ordinal >= first_page_ordinal &&
		ordinal - first_page_ordinal < mapped_page_txd_num;
}

#endif /* RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H */
