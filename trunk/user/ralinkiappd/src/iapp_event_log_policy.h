#ifndef IAPP_EVENT_LOG_POLICY_H
#define IAPP_EVENT_LOG_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

/*
 * Validate a driver-returned event table without overflowing a size
 * calculation. returned_size includes the table header (Num), and maximum
 * size is the capacity originally supplied to the driver.
 */
static inline int
iapp_event_log_table_fits(size_t returned_size, size_t event_count,
			  size_t max_events, size_t header_size,
			  size_t record_size, size_t maximum_size)
{
	if (header_size == 0 || record_size == 0 ||
	    returned_size < header_size || returned_size > maximum_size ||
	    event_count > max_events)
		return 0;

	return event_count <= (returned_size - header_size) / record_size;
}

/* Check an append without multiplying event_count by record_size. */
static inline int
iapp_event_log_append_fits(size_t current_size, size_t event_count,
			   size_t record_size, size_t max_size)
{
	if (record_size == 0 || current_size > max_size)
		return 0;

	return event_count <= (max_size - current_size) / record_size;
}


typedef ssize_t (*iapp_event_log_write_callback)(int fd, const void *buffer,
						  size_t length, void *context);
typedef int (*iapp_event_log_truncate_callback)(int fd, off_t length,
						void *context);

/* Append a whole event batch or restore the original file length on failure. */
static inline int
iapp_event_log_append_transaction(
	int fd, const void *records, size_t event_count, size_t record_size,
	off_t original_size, iapp_event_log_write_callback write_callback,
	iapp_event_log_truncate_callback truncate_callback, void *context,
	int *rollback_succeeded)
{
	const unsigned char *cursor = (const unsigned char *)records;
	size_t total_size;
	size_t offset;
	ssize_t written;
	int saved_errno;

	if (rollback_succeeded != NULL)
		*rollback_succeeded = 1;
	if (fd < 0 || original_size < 0 || write_callback == NULL ||
	    truncate_callback == NULL ||
	    (event_count != 0 && (records == NULL || record_size == 0))) {
		errno = EINVAL;
		return -1;
	}
	if (event_count == 0)
		return 0;
	if (event_count > ((size_t)-1) / record_size) {
		errno = EOVERFLOW;
		return -1;
	}
	total_size = event_count * record_size;
	offset = 0;
	while (offset < total_size) {
		written = write_callback(fd, cursor + offset,
					 total_size - offset, context);
		if (written < 0) {
			if (errno == EINTR)
				continue;
			saved_errno = errno != 0 ? errno : EIO;
			goto rollback;
		}
		if (written == 0 || (size_t)written > total_size - offset) {
			saved_errno = EIO;
			goto rollback;
		}
		offset += (size_t)written;
	}
	return 0;

rollback:
	if (truncate_callback(fd, original_size, context) != 0 &&
	    rollback_succeeded != NULL)
		*rollback_succeeded = 0;
	errno = saved_errno;
	return -1;
}

#endif /* IAPP_EVENT_LOG_POLICY_H */
