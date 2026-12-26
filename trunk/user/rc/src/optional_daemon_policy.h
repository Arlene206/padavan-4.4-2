#ifndef OPTIONAL_DAEMON_POLICY_H
#define OPTIONAL_DAEMON_POLICY_H

#include <errno.h>

#include "process_inventory.h"

/* Never report a successful stop or start a replacement on UNKNOWN. */
/* Only a complete inventory confirming ABSENT permits a daemon start. */
static inline int
optional_daemon_start_allowed(enum process_presence state)
{
	return state == PROCESS_PRESENCE_ABSENT;
}

/*
 * A complete post-stop inventory is authoritative. A nonzero stop command
 * may be compensated by a later ABSENT observation; RUNNING/UNKNOWN never
 * authorize starting a replacement.
 */
static inline int
optional_daemon_restart_can_start(int stop_status,
				  enum process_presence process_state)
{
	(void)stop_status;
	return optional_daemon_start_allowed(process_state);
}

/*
 * An UNKNOWN inventory aborts optional-daemon startup. Keep its diagnostic
 * from replacing the errno that explains why the process snapshot failed.
 */
typedef void (*optional_daemon_start_failure_logger)(const char *service_name,
						     int failure_errno);

static inline int
optional_daemon_start_failure_status(
	int scan_error, const char *service_name,
	optional_daemon_start_failure_logger logger)
{
	int failure_errno;

	if (!service_name || !service_name[0] || !logger)
		return -EINVAL;
	failure_errno = scan_error > 0 ? scan_error : EIO;
	errno = failure_errno;
	logger(service_name, failure_errno);
	errno = failure_errno;
	return -1;
}

static inline int
optional_daemon_failed_start_may_survive(enum process_presence after_stop)
{
	return after_stop != PROCESS_PRESENCE_ABSENT;
}

static inline int
optional_daemon_stop_complete(int command_status, enum process_presence state)
{
	if (command_status != 0)
		return command_status;
	return state == PROCESS_PRESENCE_ABSENT ? 0 : -1;
}

/*
 * A post-stop inventory is secondary evidence. Preserve the stop command's
 * errno when it failed; otherwise report the process postcondition failure.
 */
static inline int
optional_daemon_stop_failure_errno(int command_status, int command_errno,
				   enum process_presence state, int scan_error)
{
	if (command_status != 0)
		return command_errno > 0 ? command_errno : EIO;
	if (state == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	if (state == PROCESS_PRESENCE_RUNNING)
		return EBUSY;
	return EIO;
}

#endif
