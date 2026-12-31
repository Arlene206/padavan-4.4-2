#ifndef INFOSVR_DAEMON_FAILURE_POLICY_H
#define INFOSVR_DAEMON_FAILURE_POLICY_H

#include <errno.h>

typedef int (*infosvr_daemon_close_fn)(int);

/*
 * daemon() has already failed when this helper is called. Preserve that
 * failure across best-effort socket cleanup, whose close() may change errno.
 * A missing errno is still a failure and is normalized to EIO.
 */
static inline int
infosvr_daemon_failure_cleanup(int fd, int daemon_errno,
			       infosvr_daemon_close_fn close_fd)
{
	int saved_errno = daemon_errno > 0 ? daemon_errno : EIO;

	if (fd >= 0 && close_fd)
		(void)close_fd(fd);
	errno = saved_errno;
	return 1;
}

#endif /* INFOSVR_DAEMON_FAILURE_POLICY_H */
