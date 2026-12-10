#ifndef RAETH_QDMA_IDLE_POLICY_H
#define RAETH_QDMA_IDLE_POLICY_H

/* Bound QDMA startup polling, matching the existing PDMA idle budget. */
#define RAETH_QDMA_IDLE_POLL_LIMIT 1000U

static inline int
raeth_qdma_dma_idle_status_idle(unsigned int reg_val,
				unsigned int rx_busy_mask,
				unsigned int tx_busy_mask)
{
	return (reg_val & (rx_busy_mask | tx_busy_mask)) == 0;
}

static inline int
raeth_qdma_idle_poll_limit_reached(unsigned int polls)
{
	return polls >= RAETH_QDMA_IDLE_POLL_LIMIT;
}

#endif /* RAETH_QDMA_IDLE_POLICY_H */
