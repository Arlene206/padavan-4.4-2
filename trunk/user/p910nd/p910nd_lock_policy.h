#ifndef P910ND_LOCK_POLICY_H
#define P910ND_LOCK_POLICY_H

#include <sys/stat.h>
#include <sys/types.h>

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
