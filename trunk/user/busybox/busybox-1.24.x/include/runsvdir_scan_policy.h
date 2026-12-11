#ifndef RUNSVDIR_SCAN_POLICY_H
#define RUNSVDIR_SCAN_POLICY_H

#include <errno.h>

/*
 * A directory entry that vanished during readdir/stat is no longer a
 * service. Any other stat error leaves the scan incomplete and must not be
 * interpreted as evidence that a previously tracked service was removed.
 */
static inline int
runsvdir_stat_error_is_absent(int error_number)
{
	return error_number == ENOENT || error_number == ENOTDIR;
}

/*
 * A removed service is no longer tracked only after SIGTERM was delivered or
 * ESRCH confirms that the direct runsv child has already exited.
 */
static inline int
runsvdir_removed_service_signal_complete(int kill_status, int error_number)
{
	return kill_status == 0 ||
		(kill_status < 0 && error_number == ESRCH);
}

/*
 * A failed stat/chdir of the service root must keep the retry latch set.
 * Otherwise a later successful stat with unchanged mtime/inode can suppress
 * the scan that was missed while the directory was unavailable.
 */
static inline int
runsvdir_keep_rescan_pending(int operation_status, int rescan_pending)
{
	return rescan_pending || operation_status != 0;
}

#endif /* RUNSVDIR_SCAN_POLICY_H */
