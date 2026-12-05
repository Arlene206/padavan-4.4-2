#ifndef PADAVAN_NETUTILS_ERRNO_CLEANUP_POLICY_H
#define PADAVAN_NETUTILS_ERRNO_CLEANUP_POLICY_H

#include <errno.h>

/*
 * Preserve the primary operation's error after descriptor cleanup. A
 * successful operation has no errno to publish; a failed operation without
 * a usable errno is normalized to EIO.
 */
static inline int
netutils_errno_after_close(int operation_result, int saved_errno)
{
	if (operation_result >= 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * ifconfig() has a legacy status ABI: positive errno values are returned for
 * ioctl failures, while -1 is used for socket/name failures. Restore the
 * matching errno after close() without changing that return convention.
 */
static inline int
netutils_errno_status_after_close(int operation_status, int saved_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_status > 0)
		return operation_status;
	return saved_errno > 0 ? saved_errno : EIO;
}

#endif /* PADAVAN_NETUTILS_ERRNO_CLEANUP_POLICY_H */
