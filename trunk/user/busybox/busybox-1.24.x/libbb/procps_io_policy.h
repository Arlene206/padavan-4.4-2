#ifndef BB_PROCPS_IO_POLICY_H
#define BB_PROCPS_IO_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

/* Avoid dropping a process snapshot on a transient signal interruption. */
#define PROCPS_READ_MAX_INTERRUPTS 8U

typedef int (*procps_open_callback_t)(const char *path, int flags,
                                            void *context);

static inline int
procps_open_with_retry_cb(const char *path, int flags,
                          procps_open_callback_t callback, void *context)
{
	unsigned int interruptions = 0;

	if (!path || !callback) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		int fd = callback(path, flags, context);

		if (fd >= 0)
			return fd;
		if (errno != EINTR ||
		    interruptions >= PROCPS_READ_MAX_INTERRUPTS)
			return -1;
		++interruptions;
	}
}

static inline int
procps_system_open(const char *path, int flags, void *context)
{
	(void)context;
	return open(path, flags);
}

static inline int
procps_open_with_retry(const char *path, int flags)
{
	return procps_open_with_retry_cb(path, flags, procps_system_open, NULL);
}

typedef ssize_t (*procps_read_callback_t)(int fd, void *buffer,
                                          size_t length, void *context);

static inline ssize_t
procps_read_with_retry_cb(int fd, void *buffer, size_t length,
                          procps_read_callback_t callback, void *context)
{
	unsigned int interruptions = 0;

	if (!callback || (!buffer && length != 0)) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		ssize_t result = callback(fd, buffer, length, context);

		if (result >= 0)
			return result;
		if (errno != EINTR ||
		    interruptions >= PROCPS_READ_MAX_INTERRUPTS)
			return -1;
		++interruptions;
	}
}

static inline ssize_t
procps_system_read(int fd, void *buffer, size_t length, void *context)
{
	(void)context;
	return read(fd, buffer, length);
}

static inline ssize_t
procps_read_with_retry(int fd, void *buffer, size_t length)
{
	return procps_read_with_retry_cb(fd, buffer, length,
	                                 procps_system_read, NULL);
}

#endif /* BB_PROCPS_IO_POLICY_H */
