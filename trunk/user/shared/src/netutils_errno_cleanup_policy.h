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

#endif /* PADAVAN_NETUTILS_ERRNO_CLEANUP_POLICY_H */
