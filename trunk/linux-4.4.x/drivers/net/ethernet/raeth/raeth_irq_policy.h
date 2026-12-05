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

#endif
