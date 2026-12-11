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

static void
test_removed_service_is_retained_when_termination_is_unconfirmed(void)
{
	assert(!runsvdir_removed_service_signal_complete(-1, EPERM));
	assert(!runsvdir_removed_service_signal_complete(-1, EIO));
	assert(!runsvdir_removed_service_signal_complete(-1, EINTR));
	assert(!runsvdir_removed_service_signal_complete(-1, 0));
}

static void
test_removed_service_is_released_after_signal_or_esrch(void)
{
	assert(runsvdir_removed_service_signal_complete(0, 0));
	assert(runsvdir_removed_service_signal_complete(-1, ESRCH));
}

int
main(void)
{
	test_disappeared_directory_entries_are_absent();
	test_uncertain_stat_errors_abort_the_directory_scan();
	test_removed_service_is_retained_when_termination_is_unconfirmed();
	test_removed_service_is_released_after_signal_or_esrch();
	return EXIT_SUCCESS;
}
