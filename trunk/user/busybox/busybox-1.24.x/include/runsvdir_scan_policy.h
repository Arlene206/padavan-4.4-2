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

/*
 * runsv() returns zero when vfork fails or a control signal is already
 * pending. The service is still tracked with pid == 0, so retry the scan
 * even when the directory metadata remains unchanged.
 */
static inline int
runsvdir_spawn_result_needs_rescan(int child_pid)
{
	return child_pid <= 0;
}

#endif /* RUNSVDIR_SCAN_POLICY_H */
