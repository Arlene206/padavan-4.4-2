#ifndef NETWORKMAP_LEASE_FILE_POLICY_H
#define NETWORKMAP_LEASE_FILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * dnsmasq leases live in shared /tmp. Reject final-component symlinks and
 * non-regular objects, and avoid blocking on a substituted FIFO. Validate
 * the opened inode itself before handing the stream to the lease parser.
 */
static FILE *
networkmap_open_regular_file_nofollow(const char *path)
{
	struct stat st;
	FILE *fp;
	int fd, flags, saved_errno;

	if (!path || !path[0]) {
		errno = EINVAL;
		return NULL;
	}

	fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
	if (fd < 0)
		return NULL;

	if (fstat(fd, &st) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return NULL;
	}

	if (!S_ISREG(st.st_mode)) {
		(void)close(fd);
		errno = EINVAL;
		return NULL;
	}

	/* Clear FIFO-safe nonblocking mode after validating a regular file. */
	flags = fcntl(fd, F_GETFL);
	if (flags < 0 || fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return NULL;
	}

	fp = fdopen(fd, "r");
	if (!fp) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return NULL;
	}

	return fp;
}


#define NETWORKMAP_LEASE_MAX_EINTR_RETRIES 8U
#define NETWORKMAP_LEASE_LINE_IO_ERROR (-1)
#define NETWORKMAP_LEASE_LINE_EOF 0
#define NETWORKMAP_LEASE_LINE_OK 1
#define NETWORKMAP_LEASE_LINE_TOO_LONG 2

/*
 * Read one complete lease-file record. An overlong line is drained through
 * its newline and reported separately, so the next call always starts at a
 * record boundary. A final line without a newline is accepted when it fits.
 */
static int
networkmap_lease_read_char(FILE *stream, unsigned int *interruptions)
{
	int value;

	for (;;) {
		errno = 0;
		value = fgetc(stream);
		if (value != EOF) {
			*interruptions = 0;
			return value;
		}
		if (!ferror(stream))
			return EOF;
		if (errno != EINTR ||
		    *interruptions >= NETWORKMAP_LEASE_MAX_EINTR_RETRIES) {
			if (errno == 0)
				errno = EIO;
			return EOF;
		}
		++*interruptions;
		clearerr(stream);
	}
}

static int
networkmap_lease_read_line(FILE *stream, char *buffer, size_t capacity)
{
	size_t used = 0;
	unsigned int interruptions = 0;
	int value;

	if (!stream || !buffer || capacity < 2U) {
		errno = EINVAL;
		return NETWORKMAP_LEASE_LINE_IO_ERROR;
	}

	for (;;) {
		value = networkmap_lease_read_char(stream, &interruptions);
		if (value == EOF) {
			if (ferror(stream))
				return NETWORKMAP_LEASE_LINE_IO_ERROR;
			if (used == 0U)
				return NETWORKMAP_LEASE_LINE_EOF;
			buffer[used] = '\0';
			return NETWORKMAP_LEASE_LINE_OK;
		}

		if (used >= capacity - 1U) {
			/* The current byte is already beyond the destination bound. */
			while (value != '\n' && value != EOF) {
				value = networkmap_lease_read_char(stream,
							   &interruptions);
				if (value == EOF && ferror(stream))
					return NETWORKMAP_LEASE_LINE_IO_ERROR;
			}
			buffer[0] = '\0';
			return NETWORKMAP_LEASE_LINE_TOO_LONG;
		}

		buffer[used++] = (char)value;
		if (value == '\n') {
			buffer[used] = '\0';
			return NETWORKMAP_LEASE_LINE_OK;
		}
	}
}

#endif /* NETWORKMAP_LEASE_FILE_POLICY_H */
