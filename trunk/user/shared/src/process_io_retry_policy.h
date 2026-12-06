#ifndef PADAVAN_PROCESS_IO_RETRY_POLICY_H
#define PADAVAN_PROCESS_IO_RETRY_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

/* Bound consecutive EINTR retries for shared process I/O helpers. */
#define PROCESS_IO_MAX_INTERRUPTS 8U

static inline int
process_io_retry_interrupted(unsigned int *interruptions)
{
	if (!interruptions) {
		errno = EINVAL;
		return -1;
	}
	if (*interruptions >= PROCESS_IO_MAX_INTERRUPTS) {
		errno = EINTR;
		return -1;
	}
	++*interruptions;
	return 0;
}

typedef int (*process_io_open_callback)(const char *path, int flags,
                                                void *context);

static inline int
process_io_open_with_retry(const char *path, int flags,
                           process_io_open_callback callback, void *context)
{
	unsigned int interruptions = 0;

	if (!path || !*path || !callback) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		int fd = callback(path, flags, context);

		if (fd >= 0)
			return fd;
		if (errno != EINTR ||
		    process_io_retry_interrupted(&interruptions) != 0)
			return -1;
	}
}

static inline int
process_io_system_open(const char *path, int flags, void *context)
{
	(void)context;
	return open(path, flags);
}


/* Only absolute SEEK_SET requests are retried: repeating them is idempotent. */
typedef off_t (*process_io_lseek_set_callback)(int fd, off_t offset,
                                               void *context);

static inline off_t
process_io_lseek_set_with_retry(int fd, off_t offset,
                                process_io_lseek_set_callback callback,
                                void *context)
{
	unsigned int interruptions = 0;

	if (!callback) {
		errno = EINVAL;
		return (off_t)-1;
	}
	for (;;) {
		off_t result = callback(fd, offset, context);

		if (result != (off_t)-1)
			return result;
		if (errno != EINTR ||
		    process_io_retry_interrupted(&interruptions) != 0)
			return (off_t)-1;
	}
}

static inline off_t
process_io_system_lseek_set(int fd, off_t offset, void *context)
{
	(void)context;
	return lseek(fd, offset, SEEK_SET);
}

static inline off_t
process_io_lseek_set(int fd, off_t offset)
{
	return process_io_lseek_set_with_retry(
		fd, offset, process_io_system_lseek_set, NULL);
}


typedef ssize_t (*process_io_read_callback)(int fd, void *buffer,
                                                size_t length, void *context);
typedef ssize_t (*process_io_write_callback)(int fd, const void *buffer,
                                             size_t length, void *context);

static inline ssize_t
process_io_read_with_retry(int fd, void *buffer, size_t length,
                           process_io_read_callback callback, void *context)
{
	unsigned int interruptions = 0;

	if (!callback || (!buffer && length != 0)) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		ssize_t count = callback(fd, buffer, length, context);

		if (count >= 0)
			return count;
		if (errno != EINTR ||
		    process_io_retry_interrupted(&interruptions) != 0)
			return -1;
	}
}

static inline ssize_t
process_io_write_with_retry(int fd, const void *buffer, size_t length,
                            process_io_write_callback callback, void *context)
{
	unsigned int interruptions = 0;

	if (!callback || (!buffer && length != 0)) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		ssize_t count = callback(fd, buffer, length, context);

		if (count >= 0)
			return count;
		if (errno != EINTR ||
		    process_io_retry_interrupted(&interruptions) != 0)
			return -1;
	}
}

static inline ssize_t
process_io_system_read(int fd, void *buffer, size_t length, void *context)
{
	(void)context;
	return read(fd, buffer, length);
}

static inline ssize_t
process_io_system_write(int fd, const void *buffer, size_t length,
                        void *context)
{
	(void)context;
	return write(fd, buffer, length);
}

static inline ssize_t
process_io_read(int fd, void *buffer, size_t length)
{
	return process_io_read_with_retry(fd, buffer, length,
					  process_io_system_read, NULL);
}

static inline ssize_t
process_io_write(int fd, const void *buffer, size_t length)
{
	return process_io_write_with_retry(fd, buffer, length,
					   process_io_system_write, NULL);
}

/* Reset the consecutive EINTR budget after observable I/O progress. */
static inline void
process_io_retry_progress(unsigned int *interruptions)
{
    if (interruptions)
        *interruptions = 0;
}

/*
 * Preserve the primary read/operation error across close(2). A successful
 * close is allowed to leave errno untouched or otherwise stale; when the
 * operation succeeded, a close failure becomes the reported error.
 */
static inline int
process_io_finish_close(int operation_status, int operation_error,
                        int close_status, int close_error)
{
    if (operation_status != 0) {
        errno = operation_error > 0 ? operation_error : EIO;
        return -1;
    }
    if (close_status != 0) {
        errno = close_error > 0 ? close_error : EIO;
        return -1;
    }
    return 0;
}

#endif /* PADAVAN_PROCESS_IO_RETRY_POLICY_H */
