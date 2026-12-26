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
