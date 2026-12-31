#ifndef PADAVAN_DETECT_LINK_NOTIFICATION_POLICY_H
#define PADAVAN_DETECT_LINK_NOTIFICATION_POLICY_H

#include <errno.h>

/* Normalize launcher statuses and -1/errno PID-file signal failures. */
static inline int
detect_link_notification_status(int operation_status, int saved_errno)
{
    if (operation_status == 0)
        return 0;
    if (operation_status > 0)
        return operation_status;
    return saved_errno > 0 ? saved_errno : EIO;
}



/*
 * A live monitor can be visible in procfs before it publishes its validated
 * PID file. Retry only ENOENT, and only after a bounded readiness wait.
 */
typedef int (*detect_link_pidfile_signal_fn)(void *context, int signal_number);
typedef int (*detect_link_pidfile_ready_wait_fn)(void *context);

static inline int
detect_link_signal_with_readiness_retry(
	int signal_number, detect_link_pidfile_signal_fn signal,
	detect_link_pidfile_ready_wait_fn wait, void *context)
{
	int status, saved_errno;

	if (!signal || !wait) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	status = signal(context, signal_number);
	saved_errno = errno;
	if (status != 0 && saved_errno == ENOENT) {
		errno = 0;
		status = wait(context);
		if (status == 0) {
			errno = 0;
			status = signal(context, signal_number);
			saved_errno = errno;
		} else {
			saved_errno = errno > 0 ? errno :
				(status > 0 ? status : EIO);
		}
	}
	errno = saved_errno;
	return status;
}

/*
 * Run the monitor/hardware refresh only after successful NVRAM publication.
 * Preserve callback errors so RC commands do not report false success.
 */
typedef int (*detect_link_led_refresh_fn)(void *context);

static inline int
detect_link_led_publish_status(
	int publish_status, detect_link_led_refresh_fn refresh,
	void *context)
{
	if (publish_status != 0)
		return publish_status;
	if (!refresh)
		return EINVAL;
	return refresh(context);
}

#endif /* PADAVAN_DETECT_LINK_NOTIFICATION_POLICY_H */
