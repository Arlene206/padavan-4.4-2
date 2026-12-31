#ifndef PADAVAN_INFOSVR_LIFECYCLE_ERRNO_POLICY_H
#define PADAVAN_INFOSVR_LIFECYCLE_ERRNO_POLICY_H

#include <errno.h>

/* logmessage()/syslog may alter errno; keep the original lifecycle failure. */
static inline int
infosvr_lifecycle_error_status(int saved_errno)
{
	return saved_errno > 0 ? saved_errno : EIO;
}

static inline int
infosvr_lifecycle_stop_errno(int stop_status, int operation_errno)
{
	if (stop_status == 0)
		return 0;
	return infosvr_lifecycle_error_status(
		operation_errno > 0 ? operation_errno : stop_status);
}

static inline void
infosvr_lifecycle_restore_errno(int saved_errno)
{
	errno = infosvr_lifecycle_error_status(saved_errno);
}

#endif /* PADAVAN_INFOSVR_LIFECYCLE_ERRNO_POLICY_H */
