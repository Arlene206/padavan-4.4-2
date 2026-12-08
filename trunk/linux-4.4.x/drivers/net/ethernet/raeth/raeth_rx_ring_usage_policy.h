#ifndef RAETH_RX_RING_USAGE_POLICY_H
#define RAETH_RX_RING_USAGE_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

/*
 * RX CALC and DRX are equal in both the empty and full states. DDONE on the
 * current DRX distinguishes them; a non-equal pair uses the one-slot-empty
 * ring convention. Validate indices before arithmetic to avoid modulo-zero
 * and out-of-range descriptor accesses.
 */
static inline int
raeth_rx_ring_usage(unsigned long calc_idx, unsigned long drx_idx,
		    unsigned long desc_count, int descriptor_done,
		    unsigned long *usage)
{
	unsigned long result;

	if (!usage || !desc_count || calc_idx >= desc_count ||
	    drx_idx >= desc_count)
		return -EINVAL;

	if (calc_idx == drx_idx) {
		result = descriptor_done ? desc_count : 0UL;
	} else if (drx_idx > calc_idx) {
		result = drx_idx - calc_idx - 1UL;
	} else {
		result = desc_count - calc_idx + drx_idx - 1UL;
	}

	*usage = result;
	return 0;
}

#endif /* RAETH_RX_RING_USAGE_POLICY_H */
