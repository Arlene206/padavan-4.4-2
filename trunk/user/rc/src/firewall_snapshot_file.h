#ifndef PADAVAN_FIREWALL_SNAPSHOT_FILE_H
#define PADAVAN_FIREWALL_SNAPSHOT_FILE_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "rc_io_retry_policy.h"

#define FIREWALL_SNAPSHOT_TEMPLATE_MAX 256U

typedef int (*firewall_snapshot_mkstemp_fn)(char *path, void *context);

static inline int
firewall_snapshot_system_mkstemp(char *path, void *context)
{
	(void)context;
	return mkstemp(path);
}

/*
 * A caught signal can interrupt mkstemp's exclusive open. Restore the
 * original XXXXXX template before each bounded retry so test callbacks and
 * the caller observe the same path on every failed attempt.
 */
static inline int
firewall_snapshot_create_fd_with_ops(char *path, size_t path_size,
				      firewall_snapshot_mkstemp_fn create_fn,
				      void *context)
{
	char original[FIREWALL_SNAPSHOT_TEMPLATE_MAX];
	size_t path_length = 0;
	unsigned int interruptions = 0;

	if (!path || path_size == 0 || !create_fn) {
		errno = EINVAL;
		return -1;
	}
	while (path_length < path_size && path[path_length] != '\0')
		++path_length;
	if (path_length == 0) {
		errno = EINVAL;
		return -1;
	}
	if (path_length == path_size ||
	    path_length >= sizeof(original)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(original, path, path_length + 1);

	for (;;) {
		int fd, saved_errno;

		memcpy(path, original, path_length + 1);
		errno = 0;
		fd = create_fn(path, context);
		if (fd >= 0)
			return fd;

		saved_errno = errno ? errno : EIO;
		if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
			memcpy(path, original, path_length + 1);
			errno = saved_errno;
			return -1;
		}
	}
}

static inline int
firewall_snapshot_create_fd(char *path, size_t path_size)
{
	return firewall_snapshot_create_fd_with_ops(
		path, path_size, firewall_snapshot_system_mkstemp, NULL);
}

#endif /* PADAVAN_FIREWALL_SNAPSHOT_FILE_H */
