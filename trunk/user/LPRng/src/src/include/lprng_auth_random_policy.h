#ifndef LPRNG_AUTH_RANDOM_POLICY_H
#define LPRNG_AUTH_RANDOM_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>

#define LPRNG_AUTH_RANDOM_MAX_EINTR_RETRIES 8U

typedef int (*lprng_auth_random_open_callback)(const char *path, int flags,
                                                void *context);
typedef ssize_t (*lprng_auth_random_read_callback)(int fd, void *buffer,
                                                    size_t length,
                                                    void *context);
typedef int (*lprng_auth_random_close_callback)(int fd, void *context);

/*
 * Read an exact challenge from the kernel CSPRNG. Never fall back to rand()
 * or time-derived bytes. Bound consecutive EINTR retries, reject EOF/short
 * entropy and over-reported callback results, and close the device on every
 * post-open path while preserving the first failure.
 */
static inline int
lprng_auth_random_fill(void *buffer, size_t length,
                       lprng_auth_random_open_callback open_file,
                       lprng_auth_random_read_callback read_file,
                       lprng_auth_random_close_callback close_file,
                       void *context)
{
	unsigned char *output = (unsigned char *)buffer;
	unsigned int interruptions = 0;
	size_t offset = 0;
	int fd, result, saved_errno;
	ssize_t count;

	if (buffer == 0 || length == 0 || open_file == 0 ||
	    read_file == 0 || close_file == 0) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	fd = open_file("/dev/urandom", O_RDONLY, context);
	if (fd < 0) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	while (offset < length) {
		errno = 0;
		count = read_file(fd, output + offset, length - offset, context);
		if (count > 0) {
			if ((size_t)count > length - offset) {
				errno = EIO;
				goto error;
			}
			offset += (size_t)count;
			interruptions = 0;
			continue;
		}
		if (count == 0) {
			errno = EIO;
			goto error;
		}
		if (errno == EINTR &&
		    interruptions < LPRNG_AUTH_RANDOM_MAX_EINTR_RETRIES) {
			++interruptions;
			continue;
		}
		if (errno == 0)
			errno = EIO;
		goto error;
	}

	errno = 0;
	result = close_file(fd, context);
	if (result == 0)
		return 0;
	if (errno == 0)
		errno = EIO;
	return -1;

error:
	saved_errno = errno != 0 ? errno : EIO;
	(void)close_file(fd, context);
	errno = saved_errno;
	return -1;
}

#endif /* LPRNG_AUTH_RANDOM_POLICY_H */
