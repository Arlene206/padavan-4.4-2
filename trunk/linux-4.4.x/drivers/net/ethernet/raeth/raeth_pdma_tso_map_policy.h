#ifndef RAETH_PDMA_TSO_MAP_POLICY_H
#define RAETH_PDMA_TSO_MAP_POLICY_H

/*
 * PDMA packs two data segments into each descriptor:
 * segment 0 is the linear head in SDP0, segment 1 is SDP1,
 * segment 2 is the next descriptor's SDP0, and so on.
 */
static inline int
raeth_pdma_tso_segment_location(unsigned int first_descriptor,
			       unsigned int segment_ordinal,
			       unsigned int descriptor_count,
			       unsigned int *descriptor_index,
			       unsigned int *address_slot)
{
	unsigned int descriptor_offset;

	if (descriptor_count == 0U || first_descriptor >= descriptor_count ||
	    descriptor_index == 0 || address_slot == 0)
		return -1;

	descriptor_offset = (segment_ordinal / 2U) % descriptor_count;
	*descriptor_index = (first_descriptor + descriptor_offset) % descriptor_count;
	*address_slot = segment_ordinal % 2U;
	return 0;
}

#endif /* RAETH_PDMA_TSO_MAP_POLICY_H */
