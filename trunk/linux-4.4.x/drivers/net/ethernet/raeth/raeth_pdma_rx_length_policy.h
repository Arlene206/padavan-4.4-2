#ifndef RAETH_PDMA_RX_LENGTH_POLICY_H
#define RAETH_PDMA_RX_LENGTH_POLICY_H

/* skb_put() must stay inside the DMA-mapped payload and include an Ethernet header. */
static inline int
raeth_pdma_rx_length_valid(unsigned int packet_length,
			   unsigned int mapped_length,
			   unsigned int minimum_length)
{
	return packet_length >= minimum_length &&
	       packet_length <= mapped_length;
}

#endif /* RAETH_PDMA_RX_LENGTH_POLICY_H */
