#ifndef PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H
#define PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H

#include "netutils_errno_cleanup_policy.h"

/* Retain the interface IRQ-specific adapter for the shared cleanup policy. */
static inline int
interface_irq_errno_after_close(int irq, int saved_errno)
{
	return netutils_errno_after_close(irq, saved_errno);
}

#endif /* PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H */
