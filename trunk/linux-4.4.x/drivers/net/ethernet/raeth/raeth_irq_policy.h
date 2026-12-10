#ifndef RAETH_IRQ_POLICY_H
#define RAETH_IRQ_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

/*
 * platform_get_irq() returns a signed error code.  Do not let that value
 * wrap when the caller stores a successful IRQ number in an unsigned field.
 */
static inline int
raeth_irq_resolve_status(int irq_number, unsigned int *resolved_irq)
{
	if (!resolved_irq)
		return -EINVAL;
	if (irq_number < 0)
		return irq_number;

	*resolved_irq = (unsigned int)irq_number;
	return 0;
}

/*
 * fe_int_enable() selects the NAPI TX/RX branch before the RX-only branch.
 * Only the latter requests irq3 for the extra RSS receive ring; mirror that
 * precedence when recording which handlers need to be freed.
 */
static inline int
raeth_irq3_is_required(int irq_separate, int napi_enabled,
		       int napi_tx_rx, int napi_rx_only, int rss_enabled)
{
	return irq_separate && napi_enabled && !napi_tx_rx &&
	       napi_rx_only && rss_enabled;
}

static inline int
raeth_irq3_was_requested(int irq_separate, int napi_enabled,
			 int napi_tx_rx, int napi_rx_only,
			 int rss_enabled, int request_status)
{
	return raeth_irq3_is_required(irq_separate, napi_enabled,
				      napi_tx_rx, napi_rx_only, rss_enabled) &&
	       request_status == 0;
}

#endif
