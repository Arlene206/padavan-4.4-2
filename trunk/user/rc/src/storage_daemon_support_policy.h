#ifndef STORAGE_DAEMON_SUPPORT_POLICY_H
#define STORAGE_DAEMON_SUPPORT_POLICY_H

#include <errno.h>

/* Unknown filesystem state must never mean that an optional daemon is absent. */
static inline int
storage_daemon_support_policy(int inspect_status, int available,
                              int *supported)
{
	if (!supported) {
		errno = EINVAL;
		return EINVAL;
	}
	*supported = 0;
	if (inspect_status != 0) {
		errno = inspect_status > 0 ? inspect_status : EIO;
		return errno;
	}
	if (available != 0 && available != 1) {
		errno = EIO;
		return EIO;
	}
	*supported = available;
	return 0;
}

#endif /* STORAGE_DAEMON_SUPPORT_POLICY_H */
