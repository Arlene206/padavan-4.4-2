#ifndef MTK_ESW_IGMP_TRANSACTION_POLICY_H
#define MTK_ESW_IGMP_TRANSACTION_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

typedef int (*mtk_esw_igmp_apply_fn)(void *context);

/*
 * Apply a new software selector and its hardware representation as one
 * logical transaction. If programming fails, restore the previous selector
 * and reapply it to hardware. A failed recovery leaves the state dirty so an
 * otherwise identical future request retries the hardware configuration.
 */
static inline int
mtk_esw_igmp_apply_transaction(unsigned int *current_state,
				unsigned int requested_state,
				int *hardware_dirty,
				mtk_esw_igmp_apply_fn apply,
				void *context)
{
	unsigned int previous_state;
	int status, rollback_status;

	if (!current_state || !hardware_dirty || !apply)
		return -EINVAL;

	previous_state = *current_state;
	if (previous_state == requested_state && !*hardware_dirty)
		return 0;

	*current_state = requested_state;
	status = apply(context);
	if (status == 0) {
		*hardware_dirty = 0;
		return 0;
	}

	*current_state = previous_state;
	rollback_status = apply(context);
	*hardware_dirty = (rollback_status != 0);
	return status;
}

#endif /* MTK_ESW_IGMP_TRANSACTION_POLICY_H */
