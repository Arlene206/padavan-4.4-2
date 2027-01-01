#ifndef PADAVAN_IFCONFIG_IOCTL_POLICY_H
#define PADAVAN_IFCONFIG_IOCTL_POLICY_H

#include <errno.h>

/*
 * ifconfig() exposes ioctl failures through its legacy positive-errno
 * return value. Clear errno before each ioctl at the call site so a failure
 * that supplies no errno cannot leak an unrelated earlier error.
 */
static inline int
netutils_ifconfig_ioctl_status(int ioctl_result, int ioctl_errno)
{
	if (ioctl_result >= 0)
		return 0;
	return ioctl_errno > 0 ? ioctl_errno : EIO;
}

#endif /* PADAVAN_IFCONFIG_IOCTL_POLICY_H */
