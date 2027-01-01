#ifndef PADAVAN_LOGGER_LIFECYCLE_LOCK_H
#define PADAVAN_LOGGER_LIFECYCLE_LOCK_H

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "service_wait_policy.h"
#include "lifecycle_lock_retry_policy.h"

#define LOGGER_LIFECYCLE_LOCK_DIRECTORY "/var/lock/rc-logger"
#define LOGGER_LIFECYCLE_LOCK_FILE LOGGER_LIFECYCLE_LOCK_DIRECTORY "/lifecycle.lock"
#define LOGGER_LIFECYCLE_LOCK_WAIT_SECONDS 10

/*
 * /var/lock is sticky, but a lock file directly in a shared temporary
 * directory can be pre-created by an unprivileged user and deny PID 1
 * access for the entire boot. Keep the inode in a root-owned 0700 child.
 */
static inline int
logger_lifecycle_lock_prepare_directory_path(const char *parent_path,
						     const char *directory_path,
						     uid_t expected_uid)
{
	struct stat parent_st, directory_st;

	if (!parent_path || !*parent_path || !directory_path || !*directory_path) {
		errno = EINVAL;
		return -1;
	}
	/* stat() permits a platform /var/lock symlink; its target must be safe. */
	if (stat(parent_path, &parent_st) != 0)
		return -1;
	if (!S_ISDIR(parent_st.st_mode) || parent_st.st_uid != expected_uid ||
	    (parent_st.st_mode & S_ISVTX) == 0 ||
	    (parent_st.st_mode & S_IWOTH) == 0) {
		errno = EPERM;
		return -1;
	}
	if (mkdir(directory_path, S_IRWXU) != 0 && errno != EEXIST)
		return -1;
	/* lstat() rejects a symlink or non-directory squatting on the child. */
	if (lstat(directory_path, &directory_st) != 0)
		return -1;
	if (!S_ISDIR(directory_st.st_mode) ||
	    directory_st.st_uid != expected_uid ||
	    (directory_st.st_mode & 07777) != 0700) {
		errno = EPERM;
		return -1;
	}
	errno = 0;
	return 0;
}

/* Keep this inode stable: unlinking it while locked can split participants. */
static inline int
logger_lifecycle_lock_acquire_path(const char *path,
				       unsigned int wait_seconds)
{
	int fd, saved_errno;
	unsigned int attempt = 0;
	struct stat st;
	struct flock lock;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}
	fd = open(path, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC,
		  S_IRUSR | S_IWUSR);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    st.st_nlink != 1 || (st.st_mode & 077) != 0) {
		errno = EPERM;
		goto failed;
	}
	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0)
		goto failed;

	lock.l_type = F_WRLCK;
	lock.l_whence = SEEK_SET;
	lock.l_start = 0;
	lock.l_len = 0;
	for (;;) {
		if (fcntl(fd, F_SETLK, &lock) == 0)
			return fd;
		if (errno != EINTR && errno != EACCES && errno != EAGAIN)
			goto failed;
		if (attempt++ >= wait_seconds) {
			if (errno == EACCES || errno == EAGAIN)
				errno = EBUSY;
			goto failed;
		}
		if (service_wait_seconds(1) != 0)
			goto failed;
	}

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}

static inline int
logger_lifecycle_lock_acquire(void)
{
	if (logger_lifecycle_lock_prepare_directory_path(
		    "/var/lock", LOGGER_LIFECYCLE_LOCK_DIRECTORY, geteuid()) != 0)
		return -1;
	return logger_lifecycle_lock_acquire_path(
		LOGGER_LIFECYCLE_LOCK_FILE,
		LOGGER_LIFECYCLE_LOCK_WAIT_SECONDS);
}

static inline int
logger_lifecycle_lock_release(int fd)
{
	int saved_errno = 0;
	unsigned int interruptions = 0;
	struct flock lock;

	if (fd < 0) {
		errno = EBADF;
		return -1;
	}
	lock.l_type = F_UNLCK;
	lock.l_whence = SEEK_SET;
	lock.l_start = 0;
	lock.l_len = 0;
	while (fcntl(fd, F_SETLK, &lock) != 0) {
		if (errno == EINTR &&
		    rc_lifecycle_lock_retry_interrupted(&interruptions) == 0)
			continue;
		saved_errno = errno ? errno : EIO;
		break;
	}
	if (close(fd) != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_LOGGER_LIFECYCLE_LOCK_H */
