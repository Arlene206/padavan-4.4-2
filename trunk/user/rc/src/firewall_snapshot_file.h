#ifndef PADAVAN_FIREWALL_SNAPSHOT_FILE_H
#define PADAVAN_FIREWALL_SNAPSHOT_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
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

typedef int (*firewall_snapshot_fchmod_fn)(int fd, mode_t mode,
					       void *context);

static inline int
firewall_snapshot_system_fchmod(int fd, mode_t mode, void *context)
{
	(void)context;
	return fchmod(fd, mode);
}

static inline int
firewall_snapshot_fchmod_with_retry(int fd, mode_t mode,
				    firewall_snapshot_fchmod_fn fchmod_fn,
				    void *context)
{
	unsigned int interruptions = 0;

	for (;;) {
		int status, saved_errno;

		errno = 0;
		status = fchmod_fn(fd, mode, context);
		if (status == 0)
			return 0;
		saved_errno = errno ? errno : EIO;
		if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
			errno = saved_errno;
			return -1;
		}
	}
}

static inline int
firewall_snapshot_set_private_mode_with_ops(
	int fd, mode_t mode, firewall_snapshot_fchmod_fn fchmod_fn,
	void *context)
{
	if (fd < 0 || !fchmod_fn) {
		errno = EINVAL;
		return -1;
	}
	return firewall_snapshot_fchmod_with_retry(fd, mode, fchmod_fn,
						    context);
}

static inline int
firewall_snapshot_set_private_mode(int fd, mode_t mode)
{
	return firewall_snapshot_set_private_mode_with_ops(
		fd, mode, firewall_snapshot_system_fchmod, NULL);
}

typedef int (*firewall_snapshot_unlink_fn)(const char *path, void *context);

static inline int
firewall_snapshot_system_unlink(const char *path, void *context)
{
	(void)context;
	return unlink(path);
}

static inline int
firewall_snapshot_unlink_with_ops(const char *path,
				  firewall_snapshot_unlink_fn unlink_fn,
				  void *context)
{
	unsigned int interruptions = 0;

	if (!path || !path[0] || !unlink_fn) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		int status, saved_errno;

		errno = 0;
		status = unlink_fn(path, context);
		if (status == 0)
			return 0;
		saved_errno = errno ? errno : EIO;
		if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
			errno = saved_errno;
			return -1;
		}
	}
}

static inline int
firewall_snapshot_unlink(const char *path)
{
	return firewall_snapshot_unlink_with_ops(
		path, firewall_snapshot_system_unlink, NULL);
}

/* Transaction cleanup treats an already-absent snapshot as completed. */
static inline int
firewall_snapshot_unlink_if_present_with_ops(
	const char *path, firewall_snapshot_unlink_fn unlink_fn, void *context)
{
	int status;

	status = firewall_snapshot_unlink_with_ops(path, unlink_fn, context);
	if (status == 0 || errno == ENOENT)
		return 0;
	return -1;
}

static inline int
firewall_snapshot_unlink_if_present(const char *path)
{
	return firewall_snapshot_unlink_if_present_with_ops(
		path, firewall_snapshot_system_unlink, NULL);
}

typedef int (*firewall_snapshot_fcntl_fn)(int fd, int command,
					       int argument, void *context);

static inline int
firewall_snapshot_system_fcntl(int fd, int command, int argument,
			       void *context)
{
	(void)context;
	return fcntl(fd, command, argument);
}

static inline int
firewall_snapshot_fcntl_with_retry(int fd, int command, int argument,
				   firewall_snapshot_fcntl_fn fcntl_fn,
				   void *context)
{
	unsigned int interruptions = 0;

	for (;;) {
		int status, saved_errno;

		errno = 0;
		status = fcntl_fn(fd, command, argument, context);
		if (status >= 0)
			return status;

		saved_errno = errno ? errno : EIO;
		if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
			errno = saved_errno;
			return -1;
		}
	}
}

/*
 * Firewall snapshot writers deliberately clear FD_CLOEXEC so system()'s
 * shell can duplicate the already-open private inode. Do not let a transient
 * signal turn either fcntl gate into a spurious firewall rebuild failure.
 */
static inline int
firewall_snapshot_prepare_writer_fd_with_ops(int fd,
					     firewall_snapshot_fcntl_fn fcntl_fn,
					     void *context)
{
	int flags;

	if (fd < 0 || !fcntl_fn) {
		errno = EINVAL;
		return -1;
	}
	flags = firewall_snapshot_fcntl_with_retry(
		fd, F_GETFD, 0, fcntl_fn, context);
	if (flags < 0)
		return -1;
	if ((flags & FD_CLOEXEC) == 0)
		return 0;
	return firewall_snapshot_fcntl_with_retry(
		fd, F_SETFD, flags & ~FD_CLOEXEC, fcntl_fn, context);
}

static inline int
firewall_snapshot_prepare_writer_fd(int fd)
{
	return firewall_snapshot_prepare_writer_fd_with_ops(
		fd, firewall_snapshot_system_fcntl, NULL);
}

static inline int
firewall_snapshot_create_fd(char *path, size_t path_size)
{
	return firewall_snapshot_create_fd_with_ops(
		path, path_size, firewall_snapshot_system_mkstemp, NULL);
}

#endif /* PADAVAN_FIREWALL_SNAPSHOT_FILE_H */
