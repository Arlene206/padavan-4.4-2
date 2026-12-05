#ifndef PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H
#define PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H

#include <errno.h>

/* Keep the primary interface-query error when close() also fails. */
static inline int
interface_irq_errno_after_close(int irq, int saved_errno)
{
	if (irq >= 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

#endif /* PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H */
