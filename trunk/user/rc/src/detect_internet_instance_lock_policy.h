#ifndef DETECT_INTERNET_INSTANCE_LOCK_POLICY_H
#define DETECT_INTERNET_INSTANCE_LOCK_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

typedef int (*detect_internet_instance_lock_open_fn)(const char *, int, mode_t);
typedef int (*detect_internet_instance_lock_stat_fn)(int, struct stat *);
typedef int (*detect_internet_instance_lock_flock_fn)(int, int);
typedef int (*detect_internet_instance_lock_close_fn)(int);

/* The persistent lock inode must not be redirectable or shared by hard link. */
static int
detect_internet_instance_lock_validate_stat(const struct stat *metadata)
{
	if (!metadata)
		return EINVAL;
	if (!S_ISREG(metadata->st_mode) || metadata->st_uid != 0 ||
	    metadata->st_nlink != 1 || (metadata->st_mode & 0077) != 0)
		return EPERM;
	return 0;
}

static int
detect_internet_instance_lock_positive_errno(void)
{
	return errno > 0 ? errno : EIO;
}

static int
detect_internet_instance_lock_acquire_with_ops(
	const char *path, int *lock_fd,
	detect_internet_instance_lock_open_fn open_file,
	detect_internet_instance_lock_stat_fn stat_file,
	detect_internet_instance_lock_flock_fn flock_file,
	detect_internet_instance_lock_close_fn close_file)
{
	struct stat metadata;
	int fd, status;

	if (lock_fd)
		*lock_fd = -1;
	if (!path || !path[0] || !lock_fd || !open_file || !stat_file ||
	    !flock_file || !close_file) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	fd = open_file(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
	if (fd < 0) {
		status = detect_internet_instance_lock_positive_errno();
		errno = status;
		return status;
	}

	errno = 0;
	if (stat_file(fd, &metadata) < 0) {
		status = detect_internet_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}
	status = detect_internet_instance_lock_validate_stat(&metadata);
	if (status != 0) {
		(void)close_file(fd);
		errno = status;
		return status;
	}

	errno = 0;
	if (flock_file(fd, LOCK_EX | LOCK_NB) < 0) {
		status = detect_internet_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}

	/* Keep this descriptor open for the monitor's entire lifetime. */
	*lock_fd = fd;
	return 0;
}

static int
detect_internet_instance_lock_open_file(const char *path, int flags,
					 mode_t mode)
{
	return open(path, flags, mode);
}

static int
detect_internet_instance_lock_acquire(const char *path, int *lock_fd)
{
	return detect_internet_instance_lock_acquire_with_ops(
		path, lock_fd, detect_internet_instance_lock_open_file,
		fstat, flock, close);
}

#endif /* DETECT_INTERNET_INSTANCE_LOCK_POLICY_H */
