#ifndef RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H
#define RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H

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
