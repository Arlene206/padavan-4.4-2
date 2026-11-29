#ifndef P910ND_PIDFILE_POLICY_H
#define P910ND_PIDFILE_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <sys/types.h>

typedef int (*p910nd_pidfile_write_fn)(FILE *stream, pid_t pid, void *context);
typedef int (*p910nd_pidfile_close_fn)(FILE *stream, void *context);
typedef int (*p910nd_pidfile_unlink_fn)(const char *path, void *context);

/*
 * The PID file is the daemon's stop/ownership marker.  Do not start the
 * listener unless both the record write and stream close (including stdio
 * flush) succeed.  Remove a partial marker on either failure.
 */
static inline int
p910nd_finish_pidfile(FILE *stream, const char *path, pid_t pid,
                      p910nd_pidfile_write_fn write_fn,
                      p910nd_pidfile_close_fn close_fn,
                      p910nd_pidfile_unlink_fn unlink_fn,
                      void *context)
{
	int write_result, close_result;
	int saved_errno = 0;

	if (stream == NULL || path == NULL || write_fn == NULL ||
	    close_fn == NULL || unlink_fn == NULL) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	write_result = write_fn(stream, pid, context);
	if (write_result < 0)
		saved_errno = errno != 0 ? errno : EIO;

	/* Always close the stream, even if formatting/writing failed. */
	errno = 0;
	close_result = close_fn(stream, context);
	if (close_result < 0 && saved_errno == 0)
		saved_errno = errno != 0 ? errno : EIO;

	if (saved_errno != 0) {
		(void)unlink_fn(path, context);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

#endif
