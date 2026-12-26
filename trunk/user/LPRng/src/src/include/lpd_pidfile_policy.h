#ifndef LPD_PIDFILE_POLICY_H
#define LPD_PIDFILE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <process_io_retry_policy.h>

/* Parse one complete decimal PID record; no whitespace or partial values. */
static int lpd_pidfile_parse(const char *text, size_t length, pid_t *pid)
{
	char buffer[32];
	char *end;
	unsigned long value;
	size_t i;

	if (!text || !pid || length == 0 || length >= sizeof(buffer)) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < length; i++) {
		if (text[i] < '0' || text[i] > '9') {
			errno = EINVAL;
			return -1;
		}
	}
	memcpy(buffer, text, length);
	buffer[length] = '\0';
	errno = 0;
	value = strtoul(buffer, &end, 10);
	if (errno == ERANGE || end == buffer || *end ||
	    value <= 1 || value > (unsigned long)INT_MAX) {
		errno = EINVAL;
		return -1;
	}
	*pid = (pid_t)value;
	return 0;
}


typedef ssize_t (*lpd_pidfile_read_callback)(int fd, void *buffer,
                                              size_t length, void *context);

/* Read a bounded PID-only record without resetting the EINTR budget outside
 * the shared retry helper. Probe one extra byte when the buffer fills. */
static inline int
lpd_pidfile_read_legacy_bounded(int fd, char *buffer, size_t capacity,
                                size_t *used,
                                lpd_pidfile_read_callback read_fn,
                                void *context)
{
	ssize_t count;

	if (fd < 0 || !buffer || capacity == 0 || !used || !read_fn) {
		errno = EINVAL;
		return -1;
	}
	*used = 0;
	while (*used < capacity) {
		size_t remaining = capacity - *used;

		count = process_io_read_with_retry(fd, buffer + *used, remaining,
		                                   read_fn, context);
		if (count < 0)
			return -1;
		if ((size_t)count > remaining) {
			errno = EIO;
			return -1;
		}
		if (count == 0)
			return 0;
		*used += (size_t)count;
	}
	{
		char extra;

		count = process_io_read_with_retry(fd, &extra, 1, read_fn, context);
		if (count < 0)
			return -1;
		if (count > 0) {
			errno = EOVERFLOW;
			return -1;
		}
	}
	return 0;
}

#endif
