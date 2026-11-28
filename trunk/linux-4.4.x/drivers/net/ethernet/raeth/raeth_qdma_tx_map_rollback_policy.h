#ifndef RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H
#define RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H

/* One descriptor is initially popped. Linear and successful page chunks
 * consume subsequent entries; the failed page-map descriptor is also
 * popped but remains unmapped and must be returned to the free list. */
static inline unsigned int
raeth_qdma_tx_rollback_allocated_count(unsigned int linear_txd_num,
					       unsigned int mapped_page_txd_num)
{
	return 1U + linear_txd_num + mapped_page_txd_num;
}

static inline int
raeth_qdma_tx_rollback_entry_has_page_mapping(unsigned int ordinal,
						      unsigned int linear_txd_num,
						      unsigned int mapped_page_txd_num)
{
	return ordinal >= linear_txd_num &&
		ordinal - linear_txd_num < mapped_page_txd_num;
}

#endif /* RAETH_QDMA_TX_MAP_ROLLBACK_POLICY_H */
