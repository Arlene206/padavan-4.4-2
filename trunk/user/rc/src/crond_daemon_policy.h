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

/* Never launch a replacement while the previous scheduler may still run. */
static inline int
crond_restart_can_start(int stop_status)
{
	return stop_status == 0;
}

#endif
