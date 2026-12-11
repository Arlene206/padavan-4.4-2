#include <assert.h>
#include <errno.h>
#include <stdlib.h>

#include "../../include/runsvdir_scan_policy.h"

static void
test_disappeared_directory_entries_are_absent(void)
{
	assert(runsvdir_stat_error_is_absent(ENOENT));
	assert(runsvdir_stat_error_is_absent(ENOTDIR));
}

static void
test_uncertain_stat_errors_abort_the_directory_scan(void)
{
	assert(!runsvdir_stat_error_is_absent(EACCES));
	assert(!runsvdir_stat_error_is_absent(EIO));
	assert(!runsvdir_stat_error_is_absent(EINTR));
	assert(!runsvdir_stat_error_is_absent(ENOMEM));
}

int
main(void)
{
	test_disappeared_directory_entries_are_absent();
	test_uncertain_stat_errors_abort_the_directory_scan();
	return EXIT_SUCCESS;
}
