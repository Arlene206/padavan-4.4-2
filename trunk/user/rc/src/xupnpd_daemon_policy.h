#ifndef PADAVAN_XUPNPD_DAEMON_POLICY_H
#define PADAVAN_XUPNPD_DAEMON_POLICY_H

#include "detached_daemon_start_policy.h"

typedef detached_daemon_presence_scan_fn xupnpd_presence_scan_fn;
typedef detached_daemon_presence_wait_fn xupnpd_presence_wait_fn;

/* Preserve the XUPnPD-specific interface while sharing detached-daemon policy. */
static inline int
xupnpd_daemon_start_postcondition_with_ops(
	int launcher_status, xupnpd_presence_scan_fn scan,
	xupnpd_presence_wait_fn wait, void *context,
	unsigned int initial_wait_seconds,
	unsigned int retry_wait_seconds, unsigned int attempts)
{
	return detached_daemon_start_postcondition_with_ops(
		launcher_status, scan, wait, context, initial_wait_seconds,
		retry_wait_seconds, attempts);
}

/* Do not let unavailable executables hide a running daemon from stop. */
static inline int
xupnpd_daemon_stop_preflight(enum process_presence process_state,
			     int scan_error, int *stop_needed)
{
	if (!stop_needed) {
		errno = EINVAL;
		return EINVAL;
	}
	*stop_needed = 0;
	if (process_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (process_state == PROCESS_PRESENCE_RUNNING) {
		*stop_needed = 1;
		return 0;
	}
	if (process_state == PROCESS_PRESENCE_UNKNOWN)
		errno = scan_error > 0 ? scan_error : EIO;
	else
		errno = EIO;
	return errno;
}

static inline int
xupnpd_daemon_stop_postcondition(enum process_presence process_state,
				 int scan_error)
{
	if (process_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (process_state == PROCESS_PRESENCE_RUNNING) {
		errno = EBUSY;
		return EBUSY;
	}
	if (process_state == PROCESS_PRESENCE_UNKNOWN) {
		errno = scan_error > 0 ? scan_error : EIO;
		return errno;
	}
	errno = EIO;
	return EIO;
}

#endif /* PADAVAN_XUPNPD_DAEMON_POLICY_H */
