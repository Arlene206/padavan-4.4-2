#ifndef PADAVAN_VPN_SERVER_LIFECYCLE_LOCK_H
#define PADAVAN_VPN_SERVER_LIFECYCLE_LOCK_H

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "service_wait_policy.h"
#include "rc_io_retry_policy.h"

#ifndef VPN_SERVER_LIFECYCLE_LOCK_OPEN
#define VPN_SERVER_LIFECYCLE_LOCK_OPEN rc_io_system_open_with_mode
#endif
#ifndef VPN_SERVER_LIFECYCLE_LOCK_FCNTL
#define VPN_SERVER_LIFECYCLE_LOCK_FCNTL fcntl
#endif
#ifndef VPN_SERVER_LIFECYCLE_LOCK_CLOSE
#define VPN_SERVER_LIFECYCLE_LOCK_CLOSE close
#endif
#include "lifecycle_lock_retry_policy.h"

#define VPN_SERVER_LIFECYCLE_LOCK_FILE "/tmp/.vpns.lifecycle.lock"
#define VPN_SERVER_LIFECYCLE_LOCK_WAIT_SECONDS 10

/* Keep one stable root-private inode; never unlink it while the router runs.
 * F_SETLK record locks are process-associated, not descriptor-recursive:
 * a same-process nested acquire succeeds, and an inner F_UNLCK/close drops
 * the outer process lock too. Use *_locked helpers when already holding it. */
static inline int
vpn_server_lifecycle_lock_acquire_path(const char *path, unsigned int wait_seconds)
{
	int fd, saved_errno;
	unsigned int attempt = 0;
	struct stat st;
	struct flock lock;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}
	fd = rc_io_open_with_mode_retry(path,
			O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC,
			S_IRUSR | S_IWUSR,
			VPN_SERVER_LIFECYCLE_LOCK_OPEN, NULL);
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
		if (VPN_SERVER_LIFECYCLE_LOCK_FCNTL(fd, F_SETLK, &lock) == 0)
			return fd;
		if (errno != EINTR && errno != EACCES && errno != EAGAIN)
			goto failed;
		if (attempt++ >= wait_seconds) {
			if (errno == EACCES || errno == EAGAIN)
				errno = EBUSY;
			goto failed;
		}
		/* Do not shorten the lock wait when a signal interrupts sleep(). */
		if (service_wait_seconds(1) != 0)
			goto failed;
	}
failed:
	saved_errno = errno ? errno : EIO;
	(void)VPN_SERVER_LIFECYCLE_LOCK_CLOSE(fd);
	errno = saved_errno;
	return -1;
}

/*
 * The pathname lives in shared /tmp. Verify the sticky, root-owned directory
 * before opening the stable lock inode, so unprivileged users cannot unlink
 * and replace the name to split lifecycle serialization across inodes.
 */
static inline int
vpn_server_lifecycle_lock_tmp_directory_is_trusted(const struct stat *tmp_stat)
{
	if (!tmp_stat || !S_ISDIR(tmp_stat->st_mode) ||
	    tmp_stat->st_uid != (uid_t)0 ||
	    (tmp_stat->st_mode & S_ISVTX) == 0) {
		errno = EPERM;
		return -1;
	}
	return 0;
}

static inline int
vpn_server_lifecycle_lock_acquire(void)
{
	struct stat tmp_stat;

	if (lstat("/tmp", &tmp_stat) != 0)
		return -1;
	if (vpn_server_lifecycle_lock_tmp_directory_is_trusted(&tmp_stat) != 0)
		return -1;
	return vpn_server_lifecycle_lock_acquire_path(
		VPN_SERVER_LIFECYCLE_LOCK_FILE, VPN_SERVER_LIFECYCLE_LOCK_WAIT_SECONDS);
}

static inline int
vpn_server_lifecycle_lock_release(int fd)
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
	while (VPN_SERVER_LIFECYCLE_LOCK_FCNTL(fd, F_SETLK, &lock) != 0) {
		if (errno == EINTR &&
		    rc_lifecycle_lock_retry_interrupted(&interruptions) == 0)
			continue;
		saved_errno = errno ? errno : EIO;
		break;
	}
	if (VPN_SERVER_LIFECYCLE_LOCK_CLOSE(fd) != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_VPN_SERVER_LIFECYCLE_LOCK_H */
