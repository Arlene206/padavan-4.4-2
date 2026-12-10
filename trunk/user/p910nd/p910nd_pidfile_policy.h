#ifndef P910ND_PIDFILE_POLICY_H
#define P910ND_PIDFILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>

/*
 * Open the PID record without following links or truncating an untrusted
 * inode. Only truncate after fstat proves the descriptor is a private,
 * regular file owned by this daemon's effective UID.
 */
static inline int
p910nd_pidfile_metadata_valid(mode_t mode, uid_t owner, uid_t actual_owner,
                              nlink_t link_count)
{
	return S_ISREG(mode) && actual_owner == owner && link_count == 1 &&
	       (mode & (S_IWGRP | S_IWOTH)) == 0;
}

/*
 * Never unlink a replacement that happens to occupy the PID path after the
 * descriptor was opened. The inode identity is captured with fstat().
 */
static inline int
p910nd_pidfile_path_is_same(const char *path,
                            const struct stat *opened_status)
{
	struct stat path_status;

	if (!path || !opened_status || opened_status->st_ino == 0) {
		errno = EINVAL;
		return -1;
	}
	if (lstat(path, &path_status) != 0)
		return -1;
	if (!S_ISREG(path_status.st_mode) ||
	    path_status.st_dev != opened_status->st_dev ||
	    path_status.st_ino != opened_status->st_ino ||
	    path_status.st_nlink != 1) {
		errno = ESTALE;
		return -1;
	}
	return 0;
}

static inline int
p910nd_pidfile_unlink_if_same(const char *path,
                              const struct stat *opened_status)
{
	if (p910nd_pidfile_path_is_same(path, opened_status) != 0) {
		if (errno == ENOENT) {
			errno = 0;
			return 0;
		}
		return -1;
	}
	return unlink(path);
}


static inline int
p910nd_open_pidfile(const char *path, uid_t owner,
                    struct stat *opened_status)
{
	struct stat status;
	int fd, saved_errno;

	if (!path || path[0] == '\0' || !opened_status) {
		errno = EINVAL;
		return -1;
	}

	/* O_NONBLOCK keeps a FIFO or device from stalling validation before fstat. */
	fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &status) < 0)
		goto fail;
	if (!p910nd_pidfile_metadata_valid(status.st_mode, owner,
					   status.st_uid, status.st_nlink)) {
		errno = EINVAL;
		goto fail;
	}
	if (p910nd_pidfile_path_is_same(path, &status) != 0)
		goto fail;
	if (fchmod(fd, 0600) < 0)
		goto fail;
	/* Revalidate after permission changes and immediately before truncation. */
	if (p910nd_pidfile_path_is_same(path, &status) != 0)
		goto fail;
	if (ftruncate(fd, 0) < 0)
		goto fail;

	*opened_status = status;
	return fd;

fail:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}

typedef int (*p910nd_pidfile_write_fn)(FILE *stream, pid_t pid, void *context);
typedef int (*p910nd_pidfile_close_fn)(FILE *stream, void *context);
typedef int (*p910nd_pidfile_unlink_fn)(const char *path,
                                        const struct stat *opened_status,
                                        void *context);

/*
 * The PID file is the daemon's stop/ownership marker.  Do not start the
 * listener unless both the record write and stream close (including stdio
 * flush) succeed.  Remove a partial marker on either failure.
 */
static inline int
p910nd_finish_pidfile(FILE *stream, const char *path, pid_t pid,
                      const struct stat *opened_status,
                      p910nd_pidfile_write_fn write_fn,
                      p910nd_pidfile_close_fn close_fn,
                      p910nd_pidfile_unlink_fn unlink_fn,
                      void *context)
{
	int write_result, close_result;
	int saved_errno = 0;

	if (stream == NULL || path == NULL || opened_status == NULL ||
	    opened_status->st_ino == 0 || write_fn == NULL ||
	    close_fn == NULL || unlink_fn == NULL) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	write_result = write_fn(stream, pid, context);
	if (write_result < 0)
		saved_errno = errno != 0 ? errno : EIO;

	/* Always close the stream, even if formatting/writing failed. */
	errno = 0;
	close_result = close_fn(stream, context);
	if (close_result < 0 && saved_errno == 0)
		saved_errno = errno != 0 ? errno : EIO;

	if (saved_errno != 0) {
		(void)unlink_fn(path, opened_status, context);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

#endif
