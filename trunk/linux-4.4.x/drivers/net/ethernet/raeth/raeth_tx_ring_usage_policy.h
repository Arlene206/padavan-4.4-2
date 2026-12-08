#ifndef RAETH_TX_RING_USAGE_POLICY_H
#define RAETH_TX_RING_USAGE_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

/*
 * TX CTX and DTX identify producer and consumer positions in a circular
 * descriptor ring. When equal, DDONE distinguishes an empty ring from a full
 * one. Validate hardware indices before the caller reads the current TX
 * descriptor, and avoid arithmetic wrap in the non-equal case.
 */
static inline int
raeth_tx_ring_usage(unsigned long ctx_idx, unsigned long dtx_idx,
		    unsigned long desc_count, int descriptor_done,
		    unsigned long *usage)
{
	unsigned long result;

	if (!usage || !desc_count || ctx_idx >= desc_count ||
	    dtx_idx >= desc_count)
		return -EINVAL;

	if (ctx_idx == dtx_idx) {
		result = descriptor_done ? 0UL : desc_count;
	} else if (ctx_idx > dtx_idx) {
		result = ctx_idx - dtx_idx;
	} else {
		result = desc_count - (dtx_idx - ctx_idx);
	}

	*usage = result;
	return 0;
}

#endif /* RAETH_TX_RING_USAGE_POLICY_H */
