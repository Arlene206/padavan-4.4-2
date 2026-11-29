#ifndef P910ND_LOCK_POLICY_H
#define P910ND_LOCK_POLICY_H

#include <sys/stat.h>
#include <sys/types.h>

/*
 * The lock must refer to one regular inode with one directory entry. O_NOFOLLOW
 * rejects a symbolic link at open time; this metadata check rejects devices,
 * directories, FIFOs and hard-linked aliases after the descriptor is opened.
 */
static inline int
p910nd_lock_file_metadata_valid(mode_t mode, nlink_t link_count)
{
	return S_ISREG(mode) && link_count == 1;
}

#endif
