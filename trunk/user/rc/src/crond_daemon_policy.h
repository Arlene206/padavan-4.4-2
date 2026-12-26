#ifndef CROND_DAEMON_POLICY_H
#define CROND_DAEMON_POLICY_H

#include <errno.h>
#include <process_inventory.h>

#define CROND_START_INITIAL_WAIT_SECONDS 1
#define CROND_START_RETRY_WAIT_SECONDS 1
#define CROND_START_PROBE_ATTEMPTS 4

enum crond_restart_action {
	CROND_RESTART_ABORT = 0,
	CROND_RESTART_STOP_ONLY,
	CROND_RESTART_START
};

/* An unreadable enable selector must never authorize a destructive restart. */
static inline enum crond_restart_action
crond_restart_action_for_configuration(int config_status, int enabled)
{
	if (config_status != 0)
		return CROND_RESTART_ABORT;
	return enabled ? CROND_RESTART_START : CROND_RESTART_STOP_ONLY;
}

/* Normalize timezone setup failures before starting the scheduler. */
static inline int
crond_timezone_setup_status(int timezone_status)
{
	if (timezone_status == 0)
		return 0;
	return timezone_status > 0 ? timezone_status : EIO;
}

/* Normalize launcher and detached-child postcondition failures for RC. */
static inline int
crond_start_postcondition(int launcher_status,
			  enum process_presence process_presence)
{
	if (launcher_status != 0)
		return -1;

	if (process_presence == PROCESS_PRESENCE_RUNNING)
		return 0;
	return -1;
}

/*
 * The stop command can report a compensated signal/wait error after the
 * daemon has exited. A complete process inventory is the restart authority.
 */
static inline int
crond_restart_can_start(int stop_status, enum process_presence process_state)
{
	(void)stop_status;
	return process_state == PROCESS_PRESENCE_ABSENT;
}


enum crond_start_probe_decision { CROND_START_PROBE_ABORT=-1, CROND_START_PROBE_RETRY=0, CROND_START_PROBE_READY=1 };
static inline enum crond_start_probe_decision
crond_start_probe_decide(int launcher_status, enum process_presence state, int scan_error)
{
	if (launcher_status != 0) { errno = EIO; return CROND_START_PROBE_ABORT; }
	if (crond_start_postcondition(launcher_status, state) == 0) return CROND_START_PROBE_READY;
	if (state == PROCESS_PRESENCE_ABSENT || (state == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN))
		return CROND_START_PROBE_RETRY;
	errno = state == PROCESS_PRESENCE_UNKNOWN && scan_error > 0 ? scan_error : EIO;
	return CROND_START_PROBE_ABORT;
}

#endif
