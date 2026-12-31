#ifndef PADAVAN_FTP_DAEMON_POLICY_H
#define PADAVAN_FTP_DAEMON_POLICY_H

#include <errno.h>

#include "process_inventory.h"
#include "storage_service_stop_policy.h"

/* A failed detached launch is considered active unless absence is proven. */
static int
ftp_failed_start_may_leave_daemon(enum process_presence state)
{
	return state != PROCESS_PRESENCE_ABSENT;
}

/* Reconcile only after procfs positively confirms the final daemon absence.
 * Preserve kill_services() errors separately: a partial stop failure can
 * still leave stale FTP/UPnP rules after the process has exited. */
static inline int
ftp_stop_should_reconcile_firewall(int final_presence)
{
	return final_presence == PROCESS_PRESENCE_ABSENT;
}

/* A second inventory sample protects the firewall refresh from a daemon
 * respawning after stop_ftp_locked() confirmed absence. Surface RUNNING and
 * UNKNOWN instead of reporting a successful stop while skipping cleanup. */
static inline int
ftp_stop_firewall_state_status(int final_presence, int probe_errno)
{
	if (final_presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (final_presence == PROCESS_PRESENCE_RUNNING)
		return EBUSY;
	if (final_presence == PROCESS_PRESENCE_UNKNOWN && probe_errno > 0)
		return probe_errno;
	return EIO;
}

/*
 * Rebuilding firewall/UPnP state can interrupt active FTP data sessions.
 * Reconcile when the final daemon absence is confirmed (remove stale rules),
 * when a known ABSENT->RUNNING transition occurred, or when this call itself
 * launched the replacement daemon. An UNKNOWN inventory is never enough:
 * run_ftp() may have found an already-running daemon and refused a duplicate
 * launch, so a broad refresh would disturb a possibly active session.
 */
static inline int
ftp_start_firewall_reconcile_needed(int before, int after,
                                    int daemon_started)
{
	if (after == PROCESS_PRESENCE_ABSENT)
		return 1;
	if (after != PROCESS_PRESENCE_RUNNING)
		return 0;
	return before == PROCESS_PRESENCE_ABSENT || daemon_started != 0;
}

/*
 * restart_ftpd() may recover from a stop-command error only when a complete
 * post-stop inventory confirms ABSENT. RUNNING, UNKNOWN and invalid states
 * must not authorize a replacement launch.
 */
static inline int
ftp_restart_can_continue(int stop_status, int final_presence)
{
	(void)stop_status;
	return final_presence == PROCESS_PRESENCE_ABSENT;
}

/*
 * Once the old daemon's absence was confirmed, reconcile for a known final
 * ABSENT or RUNNING state. UNKNOWN must never authorize a broad firewall
 * restart; the caller uses this only after ftp_restart_can_continue().
 */
static inline int
ftp_restart_firewall_reconcile_needed(int stop_status, int final_presence)
{
	(void)stop_status;
	return final_presence == PROCESS_PRESENCE_ABSENT ||
	       final_presence == PROCESS_PRESENCE_RUNNING;
}

/* Never reconcile FTP firewall/UPnP state while the daemon may still
 * exist. A pre-stop observation cannot override RUNNING or UNKNOWN after
 * the stop; only complete final procfs absence authorizes cleanup. */
static inline int
ftp_storage_stop_needs_firewall_refresh(int final_presence)
{
	return ftp_stop_should_reconcile_firewall(final_presence);
}

/* A successful kill command is insufficient unless final procfs state is
 * ABSENT. Preserve any detailed service_lifecycle_stop() failure verbatim. */
static inline int
ftp_stop_status_result(int command_status, int final_presence)
{
	if (command_status != 0)
		return command_status;
	return final_presence == PROCESS_PRESENCE_ABSENT ? 0 : -1;
}

/* Do not turn an NVRAM backend error into an implicit disabled value. */
static inline int
ftp_enable_value_status(int read_status, int value, int *enabled)
{
	if (!enabled)
		return EINVAL;
	*enabled = 0;
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;
	if (value != 0 && value != 1)
		return EINVAL;
	*enabled = value;
	return 0;
}

#endif /* PADAVAN_FTP_DAEMON_POLICY_H */
