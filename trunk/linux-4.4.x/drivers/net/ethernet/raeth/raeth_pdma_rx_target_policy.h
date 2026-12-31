#ifndef RAETH_PDMA_RX_TARGET_POLICY_H
#define RAETH_PDMA_RX_TARGET_POLICY_H

/* Source port 2 is delivered through the optional GE2 pseudo interface. */
static inline int
raeth_pdma_rx_target_valid(unsigned int source_port, int pseudo_dev_present)
{
	return source_port != 2U || pseudo_dev_present;
}

#endif /* RAETH_PDMA_RX_TARGET_POLICY_H */
