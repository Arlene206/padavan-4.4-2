#ifndef PADAVAN_INFOSVR_LIFECYCLE_ERRNO_POLICY_H
#define PADAVAN_INFOSVR_LIFECYCLE_ERRNO_POLICY_H

#include <errno.h>

/* logmessage()/syslog may alter errno; keep the original lifecycle failure. */
static inline int
infosvr_lifecycle_error_status(int saved_errno)
{
	return saved_errno > 0 ? saved_errno : EIO;
}

static inline void
infosvr_lifecycle_restore_errno(int saved_errno)
{
	errno = infosvr_lifecycle_error_status(saved_errno);
}

#endif /* PADAVAN_INFOSVR_LIFECYCLE_ERRNO_POLICY_H */
