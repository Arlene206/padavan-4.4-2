#ifndef BB_PROCPS_IO_POLICY_H
#define BB_PROCPS_IO_POLICY_H

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

/* Avoid dropping a process snapshot on a transient signal interruption. */
#define PROCPS_READ_MAX_INTERRUPTS 8U

/* Only vanished procfs entries may be omitted from a complete snapshot. */
static inline int
procps_scan_error_is_gone(int error)
{
	return error == ENOENT || error == ESRCH;
}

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

typedef struct dirent *(*procps_readdir_callback_t)(DIR *directory,
                                                       void *context);

static inline struct dirent *
procps_readdir_with_retry_cb(DIR *directory,
                             procps_readdir_callback_t callback, void *context)
{
	unsigned int interruptions = 0;

	if (!directory || !callback) {
		errno = EINVAL;
		return NULL;
	}
	for (;;) {
		struct dirent *entry;

		errno = 0;
		entry = callback(directory, context);
		if (entry || errno != EINTR)
			return entry;
		if (interruptions >= PROCPS_READ_MAX_INTERRUPTS) {
			errno = EINTR;
			return NULL;
		}
		++interruptions;
	}
}

static inline struct dirent *
procps_system_readdir(DIR *directory, void *context)
{
	(void)context;
	return readdir(directory);
}

static inline struct dirent *
procps_readdir_with_retry(DIR *directory)
{
	return procps_readdir_with_retry_cb(directory, procps_system_readdir, NULL);
}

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
