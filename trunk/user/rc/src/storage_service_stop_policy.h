#ifndef STORAGE_SERVICE_STOP_POLICY_H
#define STORAGE_SERVICE_STOP_POLICY_H

#include <errno.h>

#include "process_inventory.h"

/* A storage-backed daemon is stopped only when its stop command succeeded
 * and the daemon is no longer observable. Either uncertainty blocks eject. */
static inline int
storage_service_stop_complete(int command_status, int daemon_running)
{
	if (command_status != 0 || daemon_running != 0)
		return -1;

	return 0;
}


/*
 * Preserve the stop command's errno across the final process inventory.
 * Shell/wait statuses are not errno values; a successful command followed by
 * a RUNNING or UNKNOWN inventory has a different failure cause.
 */
static inline int
storage_service_stop_failure_errno(int command_status, int command_errno,
                                   int final_presence, int final_errno)
{
	if (command_status != 0)
		return command_errno > 0 ? command_errno : EIO;

	switch (final_presence) {
	case PROCESS_PRESENCE_ABSENT:
		return 0;
	case PROCESS_PRESENCE_RUNNING:
		return EBUSY;
	case PROCESS_PRESENCE_UNKNOWN:
		return final_errno > 0 ? final_errno : EIO;
	default:
		return EIO;
	}
}


/*
 * Restart callers may recover from a stop error only after a fresh, complete
 * process inventory confirms ABSENT. Eject/teardown keeps the stricter
 * storage_service_stop_complete() requirement.
 */
static inline int
storage_service_restart_stop_compensated_by_absence(
	int command_status, enum process_presence final_presence)
{
	return command_status != 0 &&
	       final_presence == PROCESS_PRESENCE_ABSENT;
}

/* A fresh failed launch is still considered active unless absence is proven. */


static inline int
storage_service_failed_start_may_leave_daemon(int process_state)
{
	return process_state != 0; /* PROCESS_PRESENCE_ABSENT */
}

/* Preserve the first failure while still attempting every daemon in a group. */
static inline int
storage_service_stop_status_merge(int current_status, int next_status)
{
	return current_status != 0 ? current_status : next_status;
}


/*
 * Storage starts and restarts must not rebuild global firewall/UPnP state
 * from an uncertain final inventory. Reconcile when a possibly active daemon
 * is confirmed absent (stale mappings may remain), or when this invocation
 * establishes a known ABSENT->RUNNING transition / confirms its own launch.
 * UNKNOWN final presence never authorizes a broad rebuild.
 */
static inline int
storage_service_start_firewall_refresh_needed(enum process_presence initial_presence,
                                               enum process_presence final_presence,
                                               int daemon_started)
{
	if (final_presence == PROCESS_PRESENCE_ABSENT)
		return daemon_started != 0 ||
		       initial_presence == PROCESS_PRESENCE_RUNNING ||
		       initial_presence == PROCESS_PRESENCE_UNKNOWN;
	if (final_presence != PROCESS_PRESENCE_RUNNING)
		return 0;
	return initial_presence == PROCESS_PRESENCE_ABSENT || daemon_started != 0;
}

/*
 * A broad firewall/UPnP rebuild can disturb stateful dynamic-mapping daemons.
 * Request cleanup only after a possibly active daemon is confirmed ABSENT;
 * permit the shared rebuild only when every configured daemon is positively
 * ABSENT. RUNNING, UNKNOWN and invalid final states fail closed.
 */
static inline int
storage_service_stop_firewall_refresh_needed(enum process_presence initial_presence,
                                             enum process_presence final_presence)
{
	return (initial_presence == PROCESS_PRESENCE_RUNNING ||
		initial_presence == PROCESS_PRESENCE_UNKNOWN) &&
	       final_presence == PROCESS_PRESENCE_ABSENT;
}

static inline int
storage_service_stop_firewall_refresh_allowed(enum process_presence final_presence)
{
	return final_presence == PROCESS_PRESENCE_ABSENT;
}

/* A successful unmount call is insufficient if mounts remain or the final
 * /proc/mounts inventory is unknown. */
static inline int
storage_safe_remove_complete(int path_status, int fallback_status, int remaining_mounts)
{
	if (path_status != 0 || fallback_status != 0 || remaining_mounts != 0)
		return -1;
	return 0;
}

/*
 * Report the storage eject itself separately from later ancillary work such
 * as restoring /home/admin. A completed unmount remains completed even when
 * that independent housekeeping step fails.
 */
static inline int
storage_safe_remove_eject_completed(int path_status, int fallback_status,
				     int remaining_mounts)
{
	return storage_safe_remove_complete(
		path_status, fallback_status, remaining_mounts) == 0;
}

/*
 * Keep the pre-eject inventory once storage applications have stopped and
 * eject has begun. Partial per-device/fallback failures may already detach
 * earlier targets, so the caller must retain a rollback snapshot.
 */
static inline int
storage_safe_remove_snapshot_transfer_allowed(int storage_apps_stopped,
					      int eject_attempted)
{
	if ((storage_apps_stopped != 0 && storage_apps_stopped != 1) ||
	    (eject_attempted != 0 && eject_attempted != 1))
		return 0;
	return storage_apps_stopped && eject_attempted;
}

#endif
