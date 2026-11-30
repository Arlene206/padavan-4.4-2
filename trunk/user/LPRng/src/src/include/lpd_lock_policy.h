#ifndef LPD_LOCK_POLICY_H
#define LPD_LOCK_POLICY_H

#include <errno.h>

#define LPD_LOCK_EINTR_RETRY_LIMIT 8U

typedef int (*lpd_lock_apply_fn)(int fd, int operation, void *context);

/*
 * Blocking flock(), lockf() and F_SETLKW calls can be interrupted while a
 * printer queue or server waits for an active owner. Retry only EINTR and
 * bound consecutive interruptions so signal storms cannot keep a worker
 * blocked forever. Nonblocking lock contention and other errors propagate.
 */
static inline int
lpd_lock_apply_with_retry(int fd, int operation, lpd_lock_apply_fn apply_fn,
                          void *context)
{
	unsigned int interruptions = 0;
	int result, saved_errno;

	if (fd < 0 || !apply_fn) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		result = apply_fn(fd, operation, context);
		if (result >= 0)
			return 0;

		saved_errno = errno > 0 ? errno : EIO;
		if (saved_errno != EINTR ||
		    interruptions >= LPD_LOCK_EINTR_RETRY_LIMIT) {
			errno = saved_errno;
			return -1;
		}
		++interruptions;
	}
}

#endif /* LPD_LOCK_POLICY_H */
