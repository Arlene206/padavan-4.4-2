#ifndef PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H
#define PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H

#include "netutils_errno_cleanup_policy.h"

/* Retain the interface IRQ-specific adapter for the shared cleanup policy. */
static inline int
interface_irq_errno_after_close(int irq, int saved_errno)
{
	return netutils_errno_after_close(irq, saved_errno);
}

/*
 * Read-only interface ioctls can fail without a useful errno in mocked or
 * unusual driver paths. Callers clear errno immediately before ioctl so a
 * stale error cannot be mistaken for the current probe's result.
 */
static inline int
interface_probe_ioctl_errno_status(int ioctl_result, int ioctl_errno)
{
	if (ioctl_result >= 0)
		return 0;
	return ioctl_errno > 0 ? ioctl_errno : EIO;
}

#endif /* PADAVAN_INTERFACE_IRQ_ERRNO_POLICY_H */
