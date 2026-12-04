#ifndef STORAGE_SERVICE_STOP_POLICY_H
#define STORAGE_SERVICE_STOP_POLICY_H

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


/* A fresh failed launch is still considered active unless absence is proven. */
static inline int
storage_service_failed_start_may_leave_daemon(int process_state)
{
	return process_state != 0; /* PROCESS_PRESENCE_ABSENT */
}

/* UNKNOWN before/after requires conservative firewall reconciliation. */
static inline int
storage_service_process_presence_changed(int before, int after)
{
	return before < 0 || after < 0 || before != after;
}

/* Preserve the first failure while still attempting every daemon in a group. */
static inline int
storage_service_stop_status_merge(int current_status, int next_status)
{
	return current_status != 0 ? current_status : next_status;
}


/*
 * Repeated starts of an already-running daemon must not rebuild global
 * firewall/UPnP state. Reconcile when a possibly active daemon is confirmed
 * absent (stale mappings may remain), or when startup establishes a known
 * ABSENT->RUNNING transition / confirms this invocation launched it.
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

#endif
