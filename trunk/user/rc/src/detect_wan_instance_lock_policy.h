/*
 * detect_wan singleton lock policy. Process inventory is a snapshot, not a
 * mutex: concurrent WAN-up/DHCP callbacks can both observe ABSENT. Keep a
 * root-owned private flock() file open for the monitor's complete lifetime.
 */
#ifndef PADAVAN_DETECT_WAN_INSTANCE_LOCK_POLICY_H
#define PADAVAN_DETECT_WAN_INSTANCE_LOCK_POLICY_H
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

typedef int (*detect_wan_instance_lock_open_fn)(const char *, int, mode_t);
typedef int (*detect_wan_instance_lock_stat_fn)(int, struct stat *);
typedef int (*detect_wan_instance_lock_flock_fn)(int, int);
typedef int (*detect_wan_instance_lock_close_fn)(int);

static int
detect_wan_instance_lock_validate_stat(const struct stat *metadata)
{
	if (!metadata)
		return EINVAL;
	if (!S_ISREG(metadata->st_mode) || metadata->st_uid != 0 ||
	    metadata->st_nlink != 1 || (metadata->st_mode & 0077) != 0)
		return EPERM;
	return 0;
}

static int
detect_wan_instance_lock_positive_errno(void)
{
	return errno > 0 ? errno : EIO;
}

static int
detect_wan_instance_lock_acquire_with_ops(
	const char *path, int *lock_fd,
	detect_wan_instance_lock_open_fn open_file,
	detect_wan_instance_lock_stat_fn stat_file,
	detect_wan_instance_lock_flock_fn flock_file,
	detect_wan_instance_lock_close_fn close_file)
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
		status = detect_wan_instance_lock_positive_errno();
		errno = status;
		return status;
	}
	errno = 0;
	if (stat_file(fd, &metadata) < 0) {
		status = detect_wan_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}
	status = detect_wan_instance_lock_validate_stat(&metadata);
	if (status != 0) {
		(void)close_file(fd);
		errno = status;
		return status;
	}
	errno = 0;
	if (flock_file(fd, LOCK_EX | LOCK_NB) < 0) {
		status = detect_wan_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}
	*lock_fd = fd;
	return 0;
}

static int
detect_wan_instance_lock_open_file(const char *path, int flags, mode_t mode)
{
	return open(path, flags, mode);
}

static int
detect_wan_instance_lock_acquire(const char *path, int *lock_fd)
{
	return detect_wan_instance_lock_acquire_with_ops(
		path, lock_fd, detect_wan_instance_lock_open_file,
		fstat, flock, close);
}
#endif /* PADAVAN_DETECT_WAN_INSTANCE_LOCK_POLICY_H */
