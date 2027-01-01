/*
 * GPIO-button daemon singleton lock policy. Process inventory is a snapshot,
 * not a mutex: concurrent startup callers can both observe ABSENT. Hold a
 * root-owned private lock file with flock() for the daemon's full lifetime.
 */
#ifndef PADAVAN_GPIO_BTN_INSTANCE_LOCK_POLICY_H
#define PADAVAN_GPIO_BTN_INSTANCE_LOCK_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

typedef int (*gpio_btn_instance_lock_open_fn)(const char *, int, mode_t);
typedef int (*gpio_btn_instance_lock_stat_fn)(int, struct stat *);
typedef int (*gpio_btn_instance_lock_flock_fn)(int, int);
typedef int (*gpio_btn_instance_lock_close_fn)(int);

static int
gpio_btn_instance_lock_validate_stat(const struct stat *metadata)
{
	if (!metadata)
		return EINVAL;
	if (!S_ISREG(metadata->st_mode) || metadata->st_uid != 0 ||
	    metadata->st_nlink != 1 || (metadata->st_mode & 0077) != 0)
		return EPERM;
	return 0;
}

static int
gpio_btn_instance_lock_positive_errno(void)
{
	return errno > 0 ? errno : EIO;
}

static int
gpio_btn_instance_lock_acquire_with_ops(
	const char *path, int *lock_fd,
	gpio_btn_instance_lock_open_fn open_file,
	gpio_btn_instance_lock_stat_fn stat_file,
	gpio_btn_instance_lock_flock_fn flock_file,
	gpio_btn_instance_lock_close_fn close_file)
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
		status = gpio_btn_instance_lock_positive_errno();
		errno = status;
		return status;
	}

	errno = 0;
	if (stat_file(fd, &metadata) < 0) {
		status = gpio_btn_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}

	status = gpio_btn_instance_lock_validate_stat(&metadata);
	if (status != 0) {
		(void)close_file(fd);
		errno = status;
		return status;
	}

	errno = 0;
	if (flock_file(fd, LOCK_EX | LOCK_NB) < 0) {
		status = gpio_btn_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}

	*lock_fd = fd;
	return 0;
}

/*
 * A held readiness lock means the daemon has initialized its uevent socket.
 * This probe never retains ownership: successful flock means not ready, while
 * EWOULDBLOCK/EAGAIN means the daemon owns the lock.
 */
static int
gpio_btn_instance_lock_probe_with_ops(
	const char *path, int *locked,
	gpio_btn_instance_lock_open_fn open_file,
	gpio_btn_instance_lock_stat_fn stat_file,
	gpio_btn_instance_lock_flock_fn flock_file,
	gpio_btn_instance_lock_close_fn close_file)
{
	struct stat metadata;
	int fd, status, lock_status, lock_errno;

	if (locked)
		*locked = 0;
	if (!path || !path[0] || !locked || !open_file || !stat_file ||
	    !flock_file || !close_file) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	fd = open_file(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
	if (fd < 0) {
		status = gpio_btn_instance_lock_positive_errno();
		errno = status;
		return status;
	}

	errno = 0;
	if (stat_file(fd, &metadata) < 0) {
		status = gpio_btn_instance_lock_positive_errno();
		(void)close_file(fd);
		errno = status;
		return status;
	}

	status = gpio_btn_instance_lock_validate_stat(&metadata);
	if (status != 0) {
		(void)close_file(fd);
		errno = status;
		return status;
	}

	errno = 0;
	lock_status = flock_file(fd, LOCK_EX | LOCK_NB);
	lock_errno = errno;
	if (lock_status == 0) {
		*locked = 0;
	} else if (lock_errno == EWOULDBLOCK || lock_errno == EAGAIN) {
		*locked = 1;
	} else {
		status = lock_errno > 0 ? lock_errno : EIO;
		(void)close_file(fd);
		errno = status;
		return status;
	}

	errno = 0;
	if (close_file(fd) < 0) {
		status = gpio_btn_instance_lock_positive_errno();
		errno = status;
		return status;
	}
	errno = 0;
	return 0;
}

static int
gpio_btn_instance_lock_open_file(const char *path, int flags, mode_t mode)
{
	return open(path, flags, mode);
}

static int
gpio_btn_instance_lock_acquire(const char *path, int *lock_fd)
{
	return gpio_btn_instance_lock_acquire_with_ops(
		path, lock_fd, gpio_btn_instance_lock_open_file,
		fstat, flock, close);
}

static inline int
gpio_btn_instance_lock_probe(const char *path, int *locked)
{
	return gpio_btn_instance_lock_probe_with_ops(
		path, locked, gpio_btn_instance_lock_open_file,
		fstat, flock, close);
}

#endif /* PADAVAN_GPIO_BTN_INSTANCE_LOCK_POLICY_H */
