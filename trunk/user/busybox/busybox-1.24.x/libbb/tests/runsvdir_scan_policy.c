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

static void
test_root_directory_access_failure_keeps_rescan_pending(void)
{
	assert(!runsvdir_keep_rescan_pending(0, 0));
	assert(runsvdir_keep_rescan_pending(-1, 0));
	assert(runsvdir_keep_rescan_pending(0, 1));
	assert(runsvdir_keep_rescan_pending(-1, 1));
}

static void
test_failed_runsv_spawn_keeps_rescan_pending(void)
{
	assert(runsvdir_spawn_result_needs_rescan(0));
	assert(runsvdir_spawn_result_needs_rescan(-1));
	assert(!runsvdir_spawn_result_needs_rescan(1234));
}

int
main(void)
{
	test_disappeared_directory_entries_are_absent();
	test_uncertain_stat_errors_abort_the_directory_scan();
	test_removed_service_is_retained_when_termination_is_unconfirmed();
	test_removed_service_is_released_after_signal_or_esrch();
	test_root_directory_access_failure_keeps_rescan_pending();
	test_failed_runsv_spawn_keeps_rescan_pending();
	return EXIT_SUCCESS;
}
