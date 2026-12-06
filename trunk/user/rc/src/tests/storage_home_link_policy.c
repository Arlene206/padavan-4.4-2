#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "storage_home_link_policy.h"


static void
test_only_missing_or_managed_symlink_entries_are_replaceable(void)
{
	assert(storage_home_link_replace_status(0, 0, 1, 0, 1) == 0);
	assert(storage_home_link_replace_status(-1, ENOENT, 0, 0, 0) == 0);

	/* Other symlinks and non-symlink nodes are not our managed link. */
	assert(storage_home_link_replace_status(0, 0, 1, 0, 0) == EEXIST);
	assert(storage_home_link_replace_status(0, 0, 0, 0, 0) == EEXIST);
	assert(storage_home_link_replace_status(0, 0, 1, EACCES, 0) == EACCES);
	assert(storage_home_link_replace_status(0, 0, 1, ENOENT, 0) == ENOENT);
	assert(storage_home_link_replace_status(0, 0, 1, ENAMETOOLONG, 0) == ENAMETOOLONG);
	assert(storage_home_link_replace_status(-1, EACCES, 0, 0, 0) == EACCES);
	assert(storage_home_link_replace_status(-1, ENOTDIR, 0, 0, 0) == ENOTDIR);
	assert(storage_home_link_replace_status(-1, 0, 0, 0, 0) == EIO);
	assert(storage_home_link_replace_status(1, 0, 1, 0, 1) == EIO);
}

int
main(void)
{
	assert(storage_home_link_restore_status(1, -1, EACCES, -1, EIO) == 0);
	assert(storage_home_link_restore_status(0, 0, 0, 0, 0) == 0);
	assert(storage_home_link_restore_status(0, -1, ENOENT, 0, 0) == 0);
	assert(storage_home_link_restore_status(0, -1, EACCES, 0, 0) == EACCES);
	assert(storage_home_link_restore_status(0, -1, 0, 0, 0) == EIO);
	assert(storage_home_link_restore_status(0, 0, 0, -1, ENOSPC) == ENOSPC);
	assert(storage_home_link_restore_status(0, 0, 0, -1, 0) == EIO);
	test_only_missing_or_managed_symlink_entries_are_replaceable();

	puts("storage home-directory link restoration status: PASS");
	return 0;
}
