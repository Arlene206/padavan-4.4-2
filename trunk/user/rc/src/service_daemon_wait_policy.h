#ifndef PADAVAN_SERVICE_DAEMON_WAIT_POLICY_H
#define PADAVAN_SERVICE_DAEMON_WAIT_POLICY_H

#include <errno.h>
#include "process_inventory.h"

/* Generic bounded post-launch wait for daemons that detach from their
 * launcher's process. Only UNKNOWN/EAGAIN is retried: it can represent a
 * live child whose PID-file identity is not published yet. Other UNKNOWN
 * results remain fail-closed and are never treated as ABSENT. */
struct service_daemon_wait_ops {
	int (*is_running)(void *context, const char *daemon);
	int (*sleep_us)(void *context, unsigned int microseconds);
};

static int
service_daemon_wait_for_stable_presence(const char *daemon, unsigned int attempts,
					const struct service_daemon_wait_ops *ops,
					void *context)
{
	unsigned int attempt;

	if (!daemon || !*daemon || attempts == 0 || !ops ||
	    !ops->is_running || !ops->sleep_us) {
		errno = EINVAL;
		return -1;
	}

	for (attempt = 0; attempt < attempts; ++attempt) {
		int presence;
		int presence_errno;

		/* Each callback owns its errno; never inherit an earlier result. */
		errno = 0;
		presence = ops->is_running(context, daemon);
		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			presence_errno = errno > 0 ? errno : EIO;
			if (presence_errno != EAGAIN) {
				errno = presence_errno;
				return -1;
			}
			/* A bounded retry is safe: this path only waits, it sends no signal. */
		} else if (presence != PROCESS_PRESENCE_ABSENT &&
			   presence != PROCESS_PRESENCE_RUNNING) {
			errno = EIO;
			return -1;
		} else if (presence == PROCESS_PRESENCE_RUNNING) {
			errno = 0;
			if (ops->sleep_us(context, 500000U) != 0) {
				if (!errno)
					errno = EIO;
				return -1;
			}
			errno = 0;
			presence = ops->is_running(context, daemon);
			if (presence == PROCESS_PRESENCE_UNKNOWN) {
				presence_errno = errno > 0 ? errno : EIO;
				if (presence_errno != EAGAIN) {
					errno = presence_errno;
					return -1;
				}
				/* Re-enter the bounded loop if PID authority is still settling. */
			} else if (presence == PROCESS_PRESENCE_RUNNING) {
				errno = 0;
				return 0;
			} else if (presence != PROCESS_PRESENCE_ABSENT) {
				errno = EIO;
				return -1;
			}
		}
		errno = 0;
		if (ops->sleep_us(context, 100000U) != 0) {
			if (!errno)
				errno = EIO;
			return -1;
		}
	}

	errno = ETIMEDOUT;
	return -1;
}

#endif /* PADAVAN_SERVICE_DAEMON_WAIT_POLICY_H */
