#ifndef P910ND_LOCK_POLICY_H
#define P910ND_LOCK_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

/*
 * F_SETLKW can be interrupted while a second p910nd instance waits for the
 * active server's singleton lock. Retry a bounded number of consecutive
 * interruptions so unrelated signals do not abort normal startup forever.
 */
#define P910ND_LOCK_MAX_EINTR_RETRIES 8U

typedef int (*p910nd_lock_apply_fn)(int fd, struct flock *lock);

static inline int
p910nd_lock_apply_with_retry(int fd, struct flock *lock,
                             p910nd_lock_apply_fn apply_fn)
{
	unsigned int retries = 0;
	int result, saved_errno;

	if (fd < 0 || !lock || !apply_fn) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		errno = 0;
		result = apply_fn(fd, lock);
		if (result == 0)
			return 0;
		saved_errno = errno > 0 ? errno : EIO;
		if (saved_errno != EINTR ||
		    retries >= P910ND_LOCK_MAX_EINTR_RETRIES) {
			errno = saved_errno;
			return -1;
		}
		++retries;
	}
}

/*
 * A printer lock must be one regular, single-link inode owned by the daemon
 * identity and not writable by group/other. O_NOFOLLOW rejects symlinks
 * before this descriptor metadata check.
 */
static inline int
p910nd_lock_file_metadata_valid(mode_t mode, uid_t owner,
				uid_t actual_owner, nlink_t link_count)
{
	return S_ISREG(mode) &&
	       actual_owner == owner &&
	       link_count == 1 &&
	       (mode & (S_IWGRP | S_IWOTH)) == 0;
}

#endif
