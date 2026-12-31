/* Safe PID-file target and write policy shared by BusyBox PID-file users. */
#ifndef BB_PIDFILE_POLICY_H
#define BB_PIDFILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define BB_PIDFILE_MAX_EINTR 16

typedef ssize_t (*bb_pidfile_write_fn)(int, const void *, size_t);

static inline int bb_pidfile_open_flags(void)
{
	return O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY | O_CLOEXEC;
}

static inline int bb_pidfile_stat_is_safe(const struct stat *st, uid_t owner)
{
	if (st == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (!S_ISREG(st->st_mode)) {
		errno = EINVAL;
		return -1;
	}
	if (st->st_uid != owner || st->st_nlink != 1 ||
		(st->st_mode & (S_IWGRP | S_IWOTH))) {
		errno = EPERM;
		return -1;
	}
	return 0;
}

/* Refuse to truncate a pathname which no longer names the opened inode. */
static inline int bb_pidfile_path_is_same(const char *path, dev_t device,
									  ino_t inode)
{
	struct stat st;

	if (path == NULL || path[0] == '\0') {
		errno = EINVAL;
		return -1;
	}
	if (lstat(path, &st) != 0)
		return -1;
	if (!S_ISREG(st.st_mode) || st.st_dev != device || st.st_ino != inode) {
		errno = ESTALE;
		return -1;
	}
	return 0;
}

/*
 * Unlink only if lstat still sees the regular inode recorded at publication.
 * Like every pathname-based unlink, the lstat/unlink pair cannot make a
 * filesystem-wide atomic compare-and-unlink operation.
 */
static inline int bb_pidfile_unlink_if_same(const char *path, dev_t device,
									ino_t inode)
{
	struct stat st;

	if (path == NULL || path[0] == '\0') {
		errno = EINVAL;
		return -1;
	}
	if (lstat(path, &st) != 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_dev != device || st.st_ino != inode) {
		errno = ESTALE;
		return -1;
	}
	return unlink(path);
}

/* Complete short writes, retry a bounded number of EINTR results. */
static inline int bb_pidfile_write_all(int fd, const void *buffer,
									 size_t length,
									 bb_pidfile_write_fn write_fn)
{
	const char *data = (const char *)buffer;
	size_t written = 0;
	unsigned int interrupts = 0;

	if ((buffer == NULL && length != 0) || write_fn == NULL) {
		errno = EINVAL;
		return -1;
	}
	while (written < length) {
		ssize_t result = write_fn(fd, data + written, length - written);

		if (result < 0) {
			if (errno == EINTR && ++interrupts <= BB_PIDFILE_MAX_EINTR)
				continue;
			if (errno == 0)
				errno = EIO;
			return -1;
		}
		if (result == 0 || (size_t)result > length - written) {
			errno = EIO;
			return -1;
		}
		written += (size_t)result;
		interrupts = 0;
	}
	return 0;
}

#endif /* BB_PIDFILE_POLICY_H */
