#ifndef LPD_FILE_TRANSFER_POLICY_H
#define LPD_FILE_TRANSFER_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define LPD_FILE_TRANSFER_EINTR_RETRY_LIMIT 8U

#define LPD_FILE_TRANSFER_LINE_ERROR (-1)
#define LPD_FILE_TRANSFER_LINE_EOF 0
#define LPD_FILE_TRANSFER_LINE_DATA 1

/*
 * Link_line_read() returns zero both for a complete line and for a clean EOF,
 * and returns a nonzero LINK error for timeouts, partial lines or socket errors.
 * Only zero bytes with a zero status are the normal end of an LPD job stream.
 */
static inline int
lpd_file_transfer_line_result(int read_status, int read_length)
{
	if (read_status != 0 || read_length < 0) {
		if (read_status == 0)
			errno = EINVAL;
		return LPD_FILE_TRANSFER_LINE_ERROR;
	}
	return read_length == 0 ? LPD_FILE_TRANSFER_LINE_EOF :
		LPD_FILE_TRANSFER_LINE_DATA;
}

typedef ssize_t (*lpd_file_transfer_read_fn)(int fd, void *buffer,
                                              size_t length);
typedef ssize_t (*lpd_file_transfer_write_fn)(int fd, const void *buffer,
                                               size_t length);

/* A failed source read must never be mistaken for successful end-of-file. */
static inline ssize_t
lpd_file_transfer_read_retry_eintr(int fd, void *buffer, size_t length,
                                   lpd_file_transfer_read_fn read_fn)
{
	unsigned int interrupted = 0;

	if (fd < 0 || (length != 0 && buffer == NULL) || read_fn == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (length == 0)
		return 0;

	for (;;) {
		ssize_t received = read_fn(fd, buffer, length);

		if (received >= 0) {
			if ((size_t)received > length) {
				errno = EIO;
				return -1;
			}
			return received;
		}
		if (errno != EINTR ||
		    interrupted >= LPD_FILE_TRANSFER_EINTR_RETRY_LIMIT)
			return -1;
		++interrupted;
	}
}

/* A local spool file must not spin on zero progress. Retry bounded EINTR. */
static inline int
lpd_file_transfer_write_all(int fd, const void *buffer, size_t length,
                            lpd_file_transfer_write_fn write_fn)
{
	const unsigned char *cursor = (const unsigned char *)buffer;
	size_t offset = 0;
	unsigned int interrupted = 0;

	if (fd < 0 || (length != 0 && buffer == NULL) || write_fn == NULL) {
		errno = EINVAL;
		return -1;
	}

	while (offset < length) {
		ssize_t written = write_fn(fd, cursor + offset, length - offset);

		if (written < 0) {
			if (errno == EINTR &&
			    interrupted < LPD_FILE_TRANSFER_EINTR_RETRY_LIMIT) {
				++interrupted;
				continue;
			}
			return -1;
		}
		if (written == 0 || (size_t)written > length - offset) {
			errno = EIO;
			return -1;
		}
		offset += (size_t)written;
		interrupted = 0;
	}
	return 0;
}

/* Copy until clean EOF; errors on either side invalidate the whole copy. */
static inline int
lpd_file_transfer_copy_stream(int source_fd, int destination_fd,
                              void *buffer, size_t buffer_size,
                              lpd_file_transfer_read_fn read_fn,
                              lpd_file_transfer_write_fn write_fn)
{
	if (source_fd < 0 || destination_fd < 0 || !buffer || buffer_size == 0 ||
	    !read_fn || !write_fn) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		ssize_t received = lpd_file_transfer_read_retry_eintr(
			source_fd, buffer, buffer_size, read_fn);

		if (received < 0)
			return -1;
		if (received == 0)
			return 0;
		if (lpd_file_transfer_write_all(destination_fd, buffer,
		                                (size_t)received, write_fn) < 0)
			return -1;
	}
}

/*
 * Write_fd_len_timeout() returns exactly zero on success and a negative
 * value on failure. A timeout invalidates the transfer even if the write
 * helper otherwise reported success.
 */
static inline int
lpd_file_transfer_write_failed(int result, int timed_out)
{
	return result != 0 || timed_out != 0;
}

/*
 * A zero-byte read is EOF only for an unknown-length stream. Negative reads
 * are errors in both modes; timeouts remain failures even after partial I/O.
 */
static inline int
lpd_file_transfer_read_failed(int result, int timed_out, int exact_length)
{
	return timed_out != 0 || result < 0 ||
	       (exact_length != 0 && result == 0);
}

#define LPD_MAX_EXACT_FILE_LENGTH 9007199254740991.0

/*
 * RFC 1179 file lengths are unsigned decimal byte counts. Keep them inside
 * the exact-integer range of double because the legacy transfer API and job
 * accounting use double. Return 1 for a length, 0 for a non-length command,
 * and -1 for malformed, non-decimal or out-of-range lengths.
 */
static inline int
lpd_parse_file_length(const char *input, const char **filename, double *length)
{
	const unsigned char *cursor = (const unsigned char *)input;
	double value = 0.0;

	if (!input || !filename || !length) {
		errno = EINVAL;
		return -1;
	}
	while (*cursor && isspace(*cursor))
		++cursor;
	if (*cursor == '+' || *cursor == '-') {
		errno = EINVAL;
		return -1;
	}
	if (cursor[0] && cursor[1] && cursor[2] &&
	    ((tolower(cursor[0]) == 'n' && tolower(cursor[1]) == 'a' &&
	      tolower(cursor[2]) == 'n') ||
	     (tolower(cursor[0]) == 'i' && tolower(cursor[1]) == 'n' &&
	      tolower(cursor[2]) == 'f'))) {
		errno = EINVAL;
		return -1;
	}
	if (*cursor < '0' || *cursor > '9') {
		*filename = input;
		return 0;
	}

	while (*cursor >= '0' && *cursor <= '9') {
		unsigned int digit = (unsigned int)(*cursor - '0');

		if (value > 900719925474099.0 ||
		    (value == 900719925474099.0 && digit > 1U)) {
			errno = ERANGE;
			return -1;
		}
		value = value * 10.0 + (double)digit;
		++cursor;
	}
	if (*cursor && !isspace(*cursor)) {
		errno = EINVAL;
		return -1;
	}

	*filename = (const char *)cursor;
	*length = value;
	return 1;
}

/* Guard cumulative accounting against overflow and loss of integer precision. */
static inline int
lpd_file_job_size_add(double current, double next, double *total)
{
	if (!total || !(current >= 0.0) || !(next >= 0.0) ||
	    current > LPD_MAX_EXACT_FILE_LENGTH ||
	    next > LPD_MAX_EXACT_FILE_LENGTH) {
		errno = EINVAL;
		return -1;
	}
	if (current > LPD_MAX_EXACT_FILE_LENGTH - next) {
		errno = ERANGE;
		return -1;
	}
	*total = current + next;
	return 0;
}

#endif /* LPD_FILE_TRANSFER_POLICY_H */
