#ifndef RAETH_QDMA_RECLAIM_POLICY_H
#define RAETH_QDMA_RECLAIM_POLICY_H

/*
 * Convert a QDMA descriptor DMA address to an array index only when the
 * address is inside the pool and exactly aligned to a descriptor boundary.
 */
static inline int
raeth_qdma_txd_address_to_index(unsigned long long address,
				unsigned long long pool_address,
				unsigned int descriptor_count,
				unsigned int descriptor_size,
				unsigned int *descriptor_index)
{
	unsigned long long offset;

	if (!descriptor_index || descriptor_count == 0U ||
	    descriptor_size == 0U || address < pool_address)
		return -1;

	offset = address - pool_address;
	if (offset % descriptor_size != 0ULL)
		return -1;
	offset /= descriptor_size;
	if (offset >= descriptor_count)
		return -1;

	*descriptor_index = (unsigned int)offset;
	return 0;
}

/* Prevent a corrupt or cyclic NDP chain from walking the same pool forever. */
static inline int
raeth_qdma_reclaim_walk_step(unsigned int descriptor_index,
			     unsigned int descriptor_count,
			     unsigned int *visited_count)
{
	if (!visited_count || descriptor_count == 0U ||
	    descriptor_index >= descriptor_count ||
	    *visited_count >= descriptor_count)
		return -1;

	++*visited_count;
	return 0;
}

#endif /* RAETH_QDMA_RECLAIM_POLICY_H */
