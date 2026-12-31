#ifndef PADAVAN_RSTATS_NOTIFICATION_POLICY_H
#define PADAVAN_RSTATS_NOTIFICATION_POLICY_H

#include <errno.h>

/*
 * Time changes must not fail because the optional RStats service is disabled.
 * When enabled, startup/readiness and PID-bound signal errors remain visible.
 */
static inline int
rstats_time_notification_status(int config_status, int enabled,
				int start_status, int start_errno,
				int signal_status, int signal_errno)
{
	if (config_status != 0)
		return config_status;
	if (!enabled)
		return 0;
	if (start_status != 0) {
		if (start_status > 0)
			return start_status;
		return start_errno > 0 ? start_errno : EIO;
	}
	if (signal_status == 0)
		return 0;
	if (signal_status > 0)
		return signal_status;
	return signal_errno > 0 ? signal_errno : EIO;
}

#endif /* PADAVAN_RSTATS_NOTIFICATION_POLICY_H */
