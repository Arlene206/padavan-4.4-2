#ifndef PADAVAN_STORAGE_HOME_LINK_POLICY_H
#define PADAVAN_STORAGE_HOME_LINK_POLICY_H

#include <errno.h>

static inline int
storage_home_link_restore_status(int already_directory,
				 int unlink_status, int unlink_error,
				 int symlink_status, int symlink_error)
{
	if (already_directory)
		return 0;
	if (unlink_status != 0 && unlink_error != ENOENT)
		return unlink_error > 0 ? unlink_error : EIO;
	if (symlink_status != 0)
		return symlink_error > 0 ? symlink_error : EIO;
	return 0;
}

/*
 * /home/admin may be replaced only when it is the exact managed symlink to
 * /home/root, or when lstat confirms that the path is absent. A different
 * symlink is still an unrelated filesystem entry and must be preserved.
 */
static inline int
storage_home_link_replace_status(int lstat_status, int lstat_error,
				 int is_symlink, int readlink_error,
				 int is_managed_symlink)
{
	if (lstat_status == 0) {
		if (!is_symlink)
			return EEXIST;
		if (readlink_error > 0)
			return readlink_error;
		return is_managed_symlink ? 0 : EEXIST;
	}
	if (lstat_status != -1)
		return EIO;
	if (lstat_error == ENOENT)
		return 0;
	return lstat_error > 0 ? lstat_error : EIO;
}

#endif /* PADAVAN_STORAGE_HOME_LINK_POLICY_H */
