#ifndef PADAVAN_INTERFACE_MTU_POLICY_H
#define PADAVAN_INTERFACE_MTU_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * Preserve the legacy get_interface_mtu() default-value ABI, but never let
 * an ioctl failure masquerade as a successful 1500-byte MTU read through
 * errno. A missing errno is normalized to EIO.
 */
static inline int
interface_mtu_legacy_ioctl_status(int ioctl_result, int ioctl_errno)
{
	if (ioctl_result >= 0)
		return 0;
	return ioctl_errno > 0 ? ioctl_errno : EIO;
}


/* A checked MTU read never leaves a stale value on an invalid request. */
static inline int
interface_mtu_query_prepare(const char *ifname, int *mtu)
{
	if (mtu == NULL)
		return EINVAL;
	*mtu = 0;
	if (ifname == NULL || ifname[0] == '\0')
		return EINVAL;
	return 0;
}

#endif /* PADAVAN_INTERFACE_MTU_POLICY_H */
