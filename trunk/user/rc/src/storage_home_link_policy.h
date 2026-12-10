#ifndef PADAVAN_STORAGE_HOME_LINK_POLICY_H
#define PADAVAN_STORAGE_HOME_LINK_POLICY_H

#include <errno.h>

/*
 * Classify /home/admin using lstat metadata. Only a real directory or the
 * exact managed symlink is an already-satisfied state. An unrelated symlink
 * remains an error even when its target happens to be a directory.
 *
 * Returns zero for a safe existing entry or a confirmed-missing path; sets
 * path_present to distinguish those cases. All other states fail closed.
 */
static inline int
storage_home_link_inspect_status(int lstat_status, int lstat_error,
				 int is_directory, int is_symlink,
				 int readlink_error, int is_managed_symlink,
				 int *path_present)
{
	if (!path_present)
		return EINVAL;
	*path_present = 0;

	if (lstat_status == 0) {
		if (is_symlink) {
			if (readlink_error > 0)
				return readlink_error;
			if (!is_managed_symlink)
				return EEXIST;
			*path_present = 1;
			return 0;
		}
		if (!is_directory)
			return EEXIST;
		*path_present = 1;
		return 0;
	}

	if (lstat_status != -1)
		return EIO;
	if (lstat_error == ENOENT)
		return 0;
	return lstat_error > 0 ? lstat_error : EIO;
}

/* Create the managed link only after lstat has confirmed that it is absent. */
static inline int
storage_home_link_create_status(int symlink_status, int symlink_error)
{
	if (symlink_status == 0)
		return 0;
	return symlink_error > 0 ? symlink_error : EIO;
}

#endif /* PADAVAN_STORAGE_HOME_LINK_POLICY_H */
