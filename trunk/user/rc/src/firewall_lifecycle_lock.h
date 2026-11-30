#ifndef PADAVAN_FIREWALL_LIFECYCLE_LOCK_H
#define PADAVAN_FIREWALL_LIFECYCLE_LOCK_H

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define FIREWALL_LIFECYCLE_LOCK_FILE "/tmp/.firewall.lifecycle.lock"
#define FIREWALL_LIFECYCLE_LOCK_WAIT_SECONDS 10
#define FIREWALL_LIFECYCLE_LOCK_MAX_EINTR_RETRIES 8U

#ifndef FIREWALL_LIFECYCLE_LOCK_FCNTL
#define FIREWALL_LIFECYCLE_LOCK_FCNTL fcntl
#endif
#ifndef FIREWALL_LIFECYCLE_LOCK_CLOSE
#define FIREWALL_LIFECYCLE_LOCK_CLOSE close
#endif

/*
 * Bound consecutive interrupted lock operations. The caller must retain the
 * EINTR from the failed fcntl() after this helper exhausts the retry budget.
 */
static inline int
firewall_lifecycle_lock_retry_interrupted(unsigned int *interruptions)
{
	if (!interruptions) {
		errno = EINVAL;
		return 0;
	}
	if (*interruptions >= FIREWALL_LIFECYCLE_LOCK_MAX_EINTR_RETRIES)
		return 0;
	++*interruptions;
	return 1;
}

/*
 * Keep this inode stable for the router lifetime. Unlinking a POSIX record
 * lock while another process holds it can split participants across inodes.
 */
static inline int
firewall_lifecycle_lock_acquire_path(const char *path,
                                     unsigned int wait_seconds)
{
	int fd, saved_errno;
	unsigned int attempt = 0;
	unsigned int interruptions = 0;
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
		if (FIREWALL_LIFECYCLE_LOCK_FCNTL(fd, F_SETLK, &lock) == 0)
			return fd;
		if (errno == EINTR) {
			if (firewall_lifecycle_lock_retry_interrupted(&interruptions))
				continue;
			goto failed;
		}
		if (errno != EACCES && errno != EAGAIN)
			goto failed;
		if (attempt++ >= wait_seconds) {
			errno = EBUSY;
			goto failed;
		}
		/* Bounded retries keep callers from waiting forever for rc. */
		(void)sleep(1);
		interruptions = 0;
	}

failed:
	saved_errno = errno ? errno : EIO;
	(void)FIREWALL_LIFECYCLE_LOCK_CLOSE(fd);
	errno = saved_errno;
	return -1;
}

static inline int
firewall_lifecycle_lock_acquire(void)
{
	return firewall_lifecycle_lock_acquire_path(
		FIREWALL_LIFECYCLE_LOCK_FILE,
		FIREWALL_LIFECYCLE_LOCK_WAIT_SECONDS);
}

static inline int
firewall_lifecycle_lock_release(int fd)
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
	while (FIREWALL_LIFECYCLE_LOCK_FCNTL(fd, F_SETLK, &lock) != 0) {
		if (errno == EINTR &&
		    firewall_lifecycle_lock_retry_interrupted(&interruptions))
			continue;
		saved_errno = errno ? errno : EIO;
		break;
	}
	if (FIREWALL_LIFECYCLE_LOCK_CLOSE(fd) != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_FIREWALL_LIFECYCLE_LOCK_H */
