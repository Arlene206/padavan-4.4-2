#ifndef FILE_LOCK_DIRECTORY_POLICY_H
#define FILE_LOCK_DIRECTORY_POLICY_H

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

/*
 * A privileged lock file is only stable if its parent cannot be modified by
 * unrelated users. O_NOFOLLOW and inode ownership do not stop unlink/replace
 * attacks through a world-writable, non-sticky directory such as old /var/lock.
 */
static inline int
file_lock_directory_policy_validate(const struct stat *dir_status)
{
	if (!dir_status) {
		errno = EINVAL;
		return -1;
	}
	if (!S_ISDIR(dir_status->st_mode) ||
	    dir_status->st_uid != (uid_t)0 ||
	    (dir_status->st_mode & S_ISVTX) == 0) {
		errno = EPERM;
		return -1;
	}
	return 0;
}

#endif /* FILE_LOCK_DIRECTORY_POLICY_H */
