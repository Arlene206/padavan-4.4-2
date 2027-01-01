#ifndef LPRNG_AUTH_CLOSE_POLICY_H
#define LPRNG_AUTH_CLOSE_POLICY_H

#include <errno.h>

typedef int (*lprng_auth_close_callback)(int fd, void *context);

/*
 * Relinquish descriptor ownership before close(2): after an EINTR close the
 * descriptor may already be released, so retrying or closing it again can
 * affect an unrelated descriptor reused by the process. A close failure is
 * still a failed spool operation and must not be reported as success.
 */
static inline int
lprng_auth_close_fd(int *fd, lprng_auth_close_callback close_file,
                    void *context)
{
	int closing_fd;
	int result;
	int saved_errno;

	if (fd == 0 || *fd < 0 || close_file == 0) {
		errno = EINVAL;
		return -1;
	}

	closing_fd = *fd;
	*fd = -1;
	errno = 0;
	result = close_file(closing_fd, context);
	if (result == 0)
		return 0;

	saved_errno = errno != 0 ? errno : EIO;
	errno = saved_errno;
	return -1;
}

#endif /* LPRNG_AUTH_CLOSE_POLICY_H */
