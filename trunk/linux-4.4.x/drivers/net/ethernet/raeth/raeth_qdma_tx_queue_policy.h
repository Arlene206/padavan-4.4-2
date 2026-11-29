#ifndef RAETH_QDMA_TX_QUEUE_POLICY_H
#define RAETH_QDMA_TX_QUEUE_POLICY_H

/* Validate the device-local queue mapping before indexing the global QDMA ring arrays. */
static inline int
raeth_qdma_tx_ring_index(unsigned int gmac_no,
			 unsigned int queue_mapping,
			 unsigned int gmac1_queue_count,
			 unsigned int gmac2_queue_count,
			 unsigned int total_queue_count,
			 unsigned int *ring_index)
{
	unsigned int index;

	if (!ring_index || total_queue_count == 0U)
		return -1;

	if (gmac_no == 1U) {
		if (queue_mapping >= gmac1_queue_count ||
		    queue_mapping >= total_queue_count)
			return -1;
		index = queue_mapping;
	} else if (gmac_no == 2U) {
		if (queue_mapping >= gmac2_queue_count ||
		    gmac1_queue_count >= total_queue_count ||
		    queue_mapping >= total_queue_count - gmac1_queue_count)
			return -1;
		index = gmac1_queue_count + queue_mapping;
	} else {
		return -1;
	}

	*ring_index = index;
	return 0;
}

#endif /* RAETH_QDMA_TX_QUEUE_POLICY_H */
