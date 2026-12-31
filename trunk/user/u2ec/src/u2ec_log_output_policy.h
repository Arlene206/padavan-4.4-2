#ifndef U2EC_LOG_OUTPUT_POLICY_H
#define U2EC_LOG_OUTPUT_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * Open the service log without following a planted symlink or blocking on a
 * FIFO. Keep the descriptor bound to a regular file owned by this daemon and
 * reject hard-link aliases before changing its permissions.
 */
static inline FILE *
u2ec_log_open_append(const char *path)
{
	struct stat status;
	FILE *stream;
	int fd, saved_errno;

	if (!path || path[0] == '\0') {
		errno = EINVAL;
		return NULL;
	}

	fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_NOFOLLOW |
		  O_NONBLOCK | O_CLOEXEC, 0644);
	if (fd < 0)
		return NULL;

	if (fstat(fd, &status) < 0)
		goto fail;
	if (!S_ISREG(status.st_mode) || status.st_uid != geteuid() ||
	    status.st_nlink != 1) {
		errno = EINVAL;
		goto fail;
	}
	/* Keep legacy log readability without preserving world-writable modes. */
	if (fchmod(fd, 0644) < 0)
		goto fail;

	stream = fdopen(fd, "a");
	if (!stream)
		goto fail;

	return stream;

fail:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return NULL;
}

/*
 * Log messages are data, not printf format strings. Product names and other
 * externally supplied text may legitimately contain '%' conversion tokens.
 */
static inline int
u2ec_log_write_message(FILE *stream, const char *message)
{
	if (!stream || !message) {
		errno = EINVAL;
		return -1;
	}

	return fputs(message, stream) == EOF ? -1 : 0;
}

#endif /* U2EC_LOG_OUTPUT_POLICY_H */
