#ifndef RAETH_PDMA_TX_WAIT_POLICY_H
#define RAETH_PDMA_TX_WAIT_POLICY_H

/* Bound every PDMA TX descriptor poll while page_lock is held. */
#define RAETH_PDMA_TX_WAIT_POLL_LIMIT 1000U

static inline int
raeth_pdma_tx_wait_should_retry(unsigned int polls)
{
	return polls < RAETH_PDMA_TX_WAIT_POLL_LIMIT;
}

#endif /* RAETH_PDMA_TX_WAIT_POLICY_H */
