#ifndef BB_PROCPS_IO_POLICY_H
#define BB_PROCPS_IO_POLICY_H

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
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

/*
 * Read one complete bounded procfs record into a caller-owned fixed buffer.
 * Short reads are accumulated; a full buffer is followed by a one-byte probe
 * so a truncated prefix is never mistaken for a complete stat record.
 */
static inline int
procps_read_bounded_record_with(int fd, char *buffer, size_t capacity,
                                size_t *length,
                                procps_read_callback_t callback,
                                void *context)
{
	size_t used = 0;

	if (!buffer || capacity < 2U || !length || !callback) {
		errno = EINVAL;
		return -1;
	}
	while (used < capacity - 1U) {
		ssize_t count = procps_read_with_retry_cb(
			fd, buffer + used, capacity - 1U - used,
			callback, context);

		if (count < 0)
			return -1;
		if (count == 0)
			break;
		if ((size_t)count > capacity - 1U - used) {
			errno = EIO;
			return -1;
		}
		used += (size_t)count;
	}
	if (used == capacity - 1U) {
		char overflow;
		ssize_t count = procps_read_with_retry_cb(
			fd, &overflow, 1U, callback, context);

		if (count < 0)
			return -1;
		if (count > 1) {
			errno = EIO;
			return -1;
		}
		if (count > 0) {
			errno = EOVERFLOW;
			return -1;
		}
	}
	buffer[used] = '\0';
	*length = used;
	errno = 0;
	return 0;
}

/*
 * Read a complete record whose size is not known in advance. Grow the buffer
 * geometrically but never accept more than max_length bytes. One extra byte
 * is reserved as the overflow probe; the caller owns the result on success.
 */
static inline int
procps_read_bounded_record_alloc_with(int fd, char **buffer,
                                      size_t *length, size_t max_length,
                                      size_t initial_capacity,
                                      procps_read_callback_t callback,
                                      void *context)
{
	size_t maximum_capacity, capacity, used = 0;
	char *record;

	if (!buffer || !length || !callback || max_length == (size_t)-1) {
		errno = EINVAL;
		return -1;
	}
	maximum_capacity = max_length + 1U;
	capacity = initial_capacity ? initial_capacity : 1U;
	if (capacity > maximum_capacity)
		capacity = maximum_capacity;
	record = malloc(capacity);
	if (!record)
		return -1;

	for (;;) {
		ssize_t count;

		if (used == capacity) {
			size_t new_capacity;
			char *new_record;

			if (capacity >= maximum_capacity) {
				errno = EOVERFLOW;
				goto fail;
			}
			if (capacity > maximum_capacity / 2U)
				new_capacity = maximum_capacity;
			else
				new_capacity = capacity * 2U;
			if (new_capacity <= capacity)
				new_capacity = maximum_capacity;
			new_record = realloc(record, new_capacity);
			if (!new_record)
				goto fail;
			record = new_record;
			capacity = new_capacity;
		}

		count = procps_read_with_retry_cb(fd, record + used,
						  capacity - used,
						  callback, context);
		if (count < 0)
			goto fail;
		if (count == 0)
			break;
		if ((size_t)count > capacity - used) {
			errno = EIO;
			goto fail;
		}
		used += (size_t)count;
		if (used > max_length) {
			errno = EOVERFLOW;
			goto fail;
		}
	}

	record[used] = '\0';
	*buffer = record;
	*length = used;
	errno = 0;
	return 0;

fail:
	{
		int saved_error = errno ? errno : EIO;
		free(record);
		errno = saved_error;
	}
	return -1;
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
