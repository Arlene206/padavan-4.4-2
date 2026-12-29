#include <errno.h>
#include <stdio.h>

#include "storage_service_stop_policy.h"
#include "service_start_status.h"

static int
check_case(const char *name, int command_status, int daemon_running, int expected)
{
	int actual = storage_service_stop_complete(command_status, daemon_running);

	if (actual != expected) {
		fprintf(stderr, "%s: got %d, expected %d\n", name, actual, expected);
		return 1;
	}
	return 0;
}

static int
check_start_firewall_case(const char *name,
                          enum process_presence initial_presence,
                          enum process_presence final_presence,
                          int daemon_started, int expected)
{
	int actual = storage_service_start_firewall_refresh_needed(
		initial_presence, final_presence, daemon_started);

	if (actual != expected) {
		fprintf(stderr, "%s: got %d, expected %d\\n", name, actual, expected);
		return 1;
	}
	return 0;
}

static int
check_stop_failure_errno(const char *name, int command_status, int command_errno,
                         int final_presence, int final_errno, int expected)
{
	int actual = storage_service_stop_failure_errno(command_status, command_errno,
						 final_presence, final_errno);

	if (actual != expected) {
		fprintf(stderr, "%s: got errno %d, expected %d\n",
			name, actual, expected);
		return 1;
	}
	return 0;
}

static int
check_merged_status(const char *name, int current_status, int next_status, int expected)
{
	int actual = storage_service_stop_status_merge(current_status, next_status);

	if (actual != expected) {
		fprintf(stderr, "%s: got %d, expected %d\n", name, actual, expected);
		return 1;
	}
	return 0;
}

static int
check_first_start_errno(void)
{
	int saved_errno = 0;

	/* Capture the first storage start errno before later work can overwrite it. */
	saved_errno = rc_first_service_start_errno(saved_errno, -1, ENOSPC);
	if (saved_errno != ENOSPC)
		return 1;

	/* A later service failure must not replace the first operation's errno. */
	saved_errno = rc_first_service_start_errno(saved_errno, -1, EPERM);
	if (saved_errno != ENOSPC)
		return 1;

	/* Positive status-returning services own their status, not stale errno. */
	saved_errno = rc_first_service_start_errno(0, EACCES, EPERM);
	if (saved_errno != EACCES)
		return 1;

	/* An errno-less negative launch status is normalized to EIO. */
	if (rc_first_service_start_errno(0, -1, 0) != EIO)
		return 1;

	/* Successful later operations leave an earlier error unchanged. */
	return rc_first_service_start_errno(ENOSPC, 0, EBUSY) != ENOSPC;
}

static int
check_lifecycle_errno_restore(void)
{
	int lock_errno;

	/* Capture the lock failure before diagnostics, then restore it afterward. */
	errno = EBUSY;
	lock_errno = errno > 0 ? errno : EIO;
	errno = EBADF;
	rc_service_lifecycle_restore_errno(lock_errno);
	if (errno != EBUSY)
		return 1;

	/* Errno-less lock failures are normalized and remain stable after logging. */
	errno = 0;
	lock_errno = errno > 0 ? errno : EIO;
	errno = EBADF;
	rc_service_lifecycle_restore_errno(lock_errno);
	return errno != EIO;
}

int
main(void)
{
	if (check_lifecycle_errno_restore())
		return 1;
	if (check_first_start_errno())
		return 1;

	if (storage_service_failed_start_may_leave_daemon(0) ||
	    !storage_service_failed_start_may_leave_daemon(1) ||
	    !storage_service_failed_start_may_leave_daemon(-1) ||
	    !storage_service_failed_start_may_leave_daemon(9))
		return 1;

	if (check_stop_failure_errno("stop command errno wins over later probe",
			1, EINTR, PROCESS_PRESENCE_UNKNOWN, ENOENT, EINTR) ||
	    check_stop_failure_errno("errno-less shell stop failure becomes EIO",
			17, 0, PROCESS_PRESENCE_ABSENT, 0, EIO) ||
	    check_stop_failure_errno("NFS shell wait status without errno becomes EIO",
			256, 0, PROCESS_PRESENCE_ABSENT, 0, EIO) ||
	    check_stop_failure_errno("successful stop with absent daemon",
			0, EACCES, PROCESS_PRESENCE_ABSENT, EBUSY, 0) ||
	    check_stop_failure_errno("successful command with daemon still running",
			0, 0, PROCESS_PRESENCE_RUNNING, 0, EBUSY) ||
	    check_stop_failure_errno("unknown final inventory preserves probe errno",
			0, 0, PROCESS_PRESENCE_UNKNOWN, ENOENT, ENOENT) ||
	    check_stop_failure_errno("unknown final inventory without errno becomes EIO",
			0, 0, PROCESS_PRESENCE_UNKNOWN, 0, EIO) ||
	    check_stop_failure_errno("invalid final inventory fails closed",
			0, 0, (enum process_presence)9, 0, EIO))
		return 1;


	if (!storage_service_restart_stop_compensated_by_absence(
		    -1, PROCESS_PRESENCE_ABSENT) ||
	    !storage_service_restart_stop_compensated_by_absence(
		    EPERM, PROCESS_PRESENCE_ABSENT) ||
	    storage_service_restart_stop_compensated_by_absence(
		    0, PROCESS_PRESENCE_ABSENT) ||
	    storage_service_restart_stop_compensated_by_absence(
		    -1, PROCESS_PRESENCE_RUNNING) ||
	    storage_service_restart_stop_compensated_by_absence(
		    EPERM, PROCESS_PRESENCE_UNKNOWN) ||
	    storage_service_restart_stop_compensated_by_absence(
		    -1, (enum process_presence)9))
		return 1;

	/* Restart compensation must not weaken strict eject/teardown semantics. */
	if (check_case("successful stop", 0, 0, 0) ||
	    check_case("command failure", 1, 0, -1) ||
	    check_case("daemon remains", 0, 1, -1) ||
	    check_case("command and daemon failure", -1, 1, -1) ||
	    check_case("negative process query", 0, -1, -1) ||
	    check_merged_status("group stop success", 0, 0, 0) ||
	    check_merged_status("second daemon failure", 0, -1, -1) ||
	    check_merged_status("preserve first daemon failure", -2, -1, -2) ||
	    check_merged_status("rollback preserves stop failure", -1, -2, -1))
		return 1;

	/* Repeated starts and restarts reconcile only from confirmed process state. */
	if (check_start_firewall_case("stale rules after observed daemon exit",
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_ABSENT, 0, 1) ||
	    check_start_firewall_case("stale rules after unknown inventory",
		    PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT, 0, 1) ||
	    check_start_firewall_case("start from confirmed absence",
		    PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_RUNNING, 0, 1) ||
	    check_start_firewall_case("confirmed launch exited before outer snapshot",
		    PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 1, 1) ||
	    check_start_firewall_case("confirmed restart launch with unknown outer inventory",
		    PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_UNKNOWN, 1, 0) ||
	    check_start_firewall_case("confirmed launch",
		    PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_RUNNING, 1, 1) ||
	    check_start_firewall_case("launch after race",
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING, 1, 1) ||
	    check_start_firewall_case("repeated already-running start",
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING, 0, 0) ||
	    check_start_firewall_case("unknown final inventory",
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN, 1, 0) ||
	    check_start_firewall_case("unknown inventory unchanged",
		    PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN, 0, 0) ||
	    check_start_firewall_case("running without launch evidence",
		    PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_RUNNING, 0, 0) ||
	    check_start_firewall_case("already absent service",
		    PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 0, 0) ||
	    check_start_firewall_case("invalid initial inventory",
		    (enum process_presence)9, PROCESS_PRESENCE_RUNNING, 0, 0) ||
	    check_start_firewall_case("invalid final inventory",
		    PROCESS_PRESENCE_ABSENT, (enum process_presence)9, 1, 0))
		return 1;

	if (!storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_ABSENT) ||
	    !storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT) ||
	    storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT) ||
	    storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING) ||
	    storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN) ||
	    storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_RUNNING) ||
	    storage_service_stop_firewall_refresh_needed(
		    (enum process_presence)9, PROCESS_PRESENCE_ABSENT) ||
	    storage_service_stop_firewall_refresh_needed(
		    PROCESS_PRESENCE_RUNNING, (enum process_presence)9) ||
	    !storage_service_stop_firewall_refresh_allowed(PROCESS_PRESENCE_ABSENT) ||
	    storage_service_stop_firewall_refresh_allowed(PROCESS_PRESENCE_RUNNING) ||
	    storage_service_stop_firewall_refresh_allowed(PROCESS_PRESENCE_UNKNOWN) ||
	    storage_service_stop_firewall_refresh_allowed((enum process_presence)9))
		return 1;

	if (storage_safe_remove_complete(0, 0, 0) != 0 ||
	    storage_safe_remove_complete(-1, 0, 0) == 0 ||
	    storage_safe_remove_complete(0, -1, 0) == 0 ||
	    storage_safe_remove_complete(0, 0, 1) == 0 ||
	    storage_safe_remove_complete(0, 0, -1) == 0)
		return 1;

	/*
	 * A failed /home/admin housekeeping step happens after eject completion;
	 * it must not turn an already verified unmount into an incomplete eject.
	 */
	if (!storage_safe_remove_eject_completed(0, 0, 0) ||
	    storage_safe_remove_eject_completed(-1, 0, 0) ||
	    storage_safe_remove_eject_completed(0, -1, 0) ||
	    storage_safe_remove_eject_completed(0, 0, 1) ||
	    storage_safe_remove_eject_completed(0, 0, -1))
		return 1;

	/* Keep the snapshot only after a verified service stop and eject start. */
	if (storage_safe_remove_snapshot_transfer_allowed(0, 0) ||
	    storage_safe_remove_snapshot_transfer_allowed(0, 1) ||
	    storage_safe_remove_snapshot_transfer_allowed(1, 0) ||
	    !storage_safe_remove_snapshot_transfer_allowed(1, 1) ||
	    storage_safe_remove_snapshot_transfer_allowed(2, 1) ||
	    storage_safe_remove_snapshot_transfer_allowed(1, -1))
		return 1;
	puts("storage daemon start/stop and tri-state firewall policies: PASS");
	return 0;
}
