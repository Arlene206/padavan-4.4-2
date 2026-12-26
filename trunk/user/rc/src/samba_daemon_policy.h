#ifndef PADAVAN_SAMBA_DAEMON_POLICY_H
#define PADAVAN_SAMBA_DAEMON_POLICY_H

#include <errno.h>
#include "process_presence_start_policy.h"

/*
 * Wait for confirmed daemon presence across a settling interval. UNKNOWN is
 * not ABSENT: retry only the transient EAGAIN identity race within the
 * bounded probe budget; permanent inventory errors remain fail-closed.
 */
struct samba_daemon_wait_ops {
	enum process_presence (*get_presence)(void *context, const char *daemon);
	int (*sleep_us)(void *context, unsigned int microseconds);
};

/* UNKNOWN and invalid snapshots mean a failed start may still be active. */
static int
samba_failed_start_may_leave_daemon(enum process_presence state)
{
	return state != PROCESS_PRESENCE_ABSENT;
}

/*
 * A nonzero stop-command result is compensated only by a complete inventory
 * proving that the old daemon is absent. Other states remain fail-closed.
 */
static int
samba_stop_error_compensated_by_absence(int stop_status,
					enum process_presence final_state)
{
	return stop_status != 0 && final_state == PROCESS_PRESENCE_ABSENT;
}


static int
samba_daemon_wait_for_stable_presence(const char *daemon,
				      unsigned int attempts,
				      const struct samba_daemon_wait_ops *ops,
				      void *context)
{
	unsigned int attempt;
	int state_errno;
	enum process_presence state;

	if (!daemon || !*daemon || attempts == 0 || !ops ||
	    !ops->get_presence || !ops->sleep_us) {
		errno = EINVAL;
		return -1;
	}

	for (attempt = 0; attempt < attempts; ++attempt) {
		errno = 0;
		state = ops->get_presence(context, daemon);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			state_errno = errno > 0 ? errno : EIO;
			if (!process_presence_start_retryable_unknown(state, state_errno)) {
				errno = state_errno;
				return -1;
			}
		} else if (state != PROCESS_PRESENCE_ABSENT &&
			   state != PROCESS_PRESENCE_RUNNING) {
			errno = EIO;
			return -1;
		}
		if (state == PROCESS_PRESENCE_RUNNING) {
			if (ops->sleep_us(context, 500000U) != 0) {
				if (!errno)
					errno = EIO;
				return -1;
			}
			errno = 0;
			state = ops->get_presence(context, daemon);
			if (state == PROCESS_PRESENCE_UNKNOWN) {
				state_errno = errno > 0 ? errno : EIO;
				if (!process_presence_start_retryable_unknown(state, state_errno)) {
					errno = state_errno;
					return -1;
				}
			} else if (state != PROCESS_PRESENCE_ABSENT &&
				   state != PROCESS_PRESENCE_RUNNING) {
				errno = EIO;
				return -1;
			}
			if (state == PROCESS_PRESENCE_RUNNING)
				return 0;
		}
		if (attempt + 1 < attempts &&
		    ops->sleep_us(context, 100000U) != 0) {
			if (!errno)
				errno = EIO;
			return -1;
		}
	}

	errno = ETIMEDOUT;
	return -1;
}

#endif /* PADAVAN_SAMBA_DAEMON_POLICY_H */
