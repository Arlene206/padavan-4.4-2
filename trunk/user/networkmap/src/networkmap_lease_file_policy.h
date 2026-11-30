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

#endif /* NETWORKMAP_LEASE_FILE_POLICY_H */
