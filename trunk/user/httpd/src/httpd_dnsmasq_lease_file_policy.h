#ifndef HTTPD_DNSMASQ_LEASE_FILE_POLICY_H
#define HTTPD_DNSMASQ_LEASE_FILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * The leases path is in shared /tmp. Avoid following a substituted final
 * symlink and avoid blocking when an untrusted FIFO occupies the pathname.
 * Validate the opened inode (not a separate pathname stat) before returning
 * a descriptor to be wrapped by fdopen().
 */
static int
httpd_open_regular_file_nofollow(const char *path)
{
	struct stat st;
	int fd, flags, saved_errno;

	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}

	fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
	if (fd < 0)
		return -1;

	if (fstat(fd, &st) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}

	if (!S_ISREG(st.st_mode)) {
		(void)close(fd);
		errno = EINVAL;
		return -1;
	}

	/* Restore blocking semantics after the FIFO-safe open and regular check. */
	flags = fcntl(fd, F_GETFL);
	if (flags < 0 || fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}

	return fd;
}

/* Wrap the already-verified descriptor; never reopen the shared pathname. */
static FILE *
httpd_open_regular_file_stream(const char *path)
{
	int fd, saved_errno;
	FILE *fp;

	fd = httpd_open_regular_file_nofollow(path);
	if (fd < 0)
		return NULL;

	fp = fdopen(fd, "r");
	if (!fp) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
	}
	return fp;
}

#endif /* HTTPD_DNSMASQ_LEASE_FILE_POLICY_H */
