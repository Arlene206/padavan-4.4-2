#ifndef PADAVAN_PROCESS_PRESENCE_START_POLICY_H
#define PADAVAN_PROCESS_PRESENCE_START_POLICY_H

#include <errno.h>
#include <process_inventory.h>

/* Decide whether an observed process can be started, notified, or must be
 * left untouched. UNKNOWN is never treated as ABSENT or RUNNING. */
enum process_presence_start_action {
	PROCESS_PRESENCE_START_ABORT = -1,
	PROCESS_PRESENCE_START_NEW = 0,
	PROCESS_PRESENCE_START_NOTIFY = 1
};

#define PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS 2

/* Only consecutive, confirmed ABSENT scans count toward watchdog recovery.
 * RUNNING, UNKNOWN and invalid states all break the absence streak. */
static inline int
process_presence_absence_streak_update(int previous_streak,
				       enum process_presence presence)
{
	if (presence != PROCESS_PRESENCE_ABSENT)
		return 0;
	if (previous_streak < 0)
		return 1;
	if (previous_streak >= PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS)
		return PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS;
	return previous_streak + 1;
}

static inline enum process_presence_start_action
process_presence_start_action_for_state(enum process_presence presence)
{
	if (presence == PROCESS_PRESENCE_ABSENT)
		return PROCESS_PRESENCE_START_NEW;
	if (presence == PROCESS_PRESENCE_RUNNING)
		return PROCESS_PRESENCE_START_NOTIFY;
	return PROCESS_PRESENCE_START_ABORT;
}

/* Report requested monitor startup failures without treating RUNNING as an
 * error. An UNKNOWN inventory must fail closed and remain visible to callers. */
static inline int
process_presence_start_status_for_action(
	enum process_presence_start_action action,
	int inventory_error, int launch_status)
{
	switch (action) {
	case PROCESS_PRESENCE_START_NEW:
		return launch_status;
	case PROCESS_PRESENCE_START_NOTIFY:
		return 0;
	case PROCESS_PRESENCE_START_ABORT:
		return inventory_error > 0 ? inventory_error : EIO;
	default:
		return EIO;
	}
}

/* A detached daemon is started only after its child is confirmed RUNNING. */
#define PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS 1
#define PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS 1
#define PROCESS_PRESENCE_START_PROBE_ATTEMPTS 4

/* A pre-existing process must pass the same bounded startup probe as a new
 * launch. Only a process absent before this call may be rolled back on failure. */
static inline int
process_presence_start_probe_required(int preflight_status)
{
	return preflight_status >= 0;
}

static inline int
process_presence_start_rollback_allowed(int preflight_status)
{
	return preflight_status == 0;
}

static inline int
process_presence_start_postcondition(int launcher_status,
				     enum process_presence process_state)
{
	if (launcher_status != 0)
		return launcher_status;
	return process_state == PROCESS_PRESENCE_RUNNING ? 0 : -1;
}

/* A same-name process may be alive before its PID-file authority is published.
 * During a bounded startup probe, only UNKNOWN/EAGAIN is a retryable miss;
 * other UNKNOWN results remain fatal and must never be treated as readiness. */
static inline int
process_presence_start_retryable_unknown(enum process_presence state,
					 int state_errno)
{
	return state == PROCESS_PRESENCE_UNKNOWN && state_errno == EAGAIN;
}

/* A daemon is ready only after its PID-file identity and executable agree. */
static inline int
process_presence_start_pidfile_ready(enum process_presence pidfile_state,
				     int executable_identity_match)
{
	return pidfile_state == PROCESS_PRESENCE_RUNNING &&
		executable_identity_match == 1;
}

#endif /* PADAVAN_PROCESS_PRESENCE_START_POLICY_H */
