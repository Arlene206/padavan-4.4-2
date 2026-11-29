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
 * The detect_link monitor reads front-LED visibility from NVRAM when it
 * handles SIGHUP. Never send that refresh after a failed setting publication:
 * the daemon would re-read stale state and the caller would see false success.
 */
typedef void (*detect_link_front_led_refresh_fn)(void *context);

static inline int
detect_link_front_led_publish_status(
	int publish_status, detect_link_front_led_refresh_fn refresh,
	void *context)
{
	if (publish_status != 0)
		return publish_status;
	if (!refresh)
		return EINVAL;
	refresh(context);
	return 0;
}

#endif /* PADAVAN_DETECT_LINK_NOTIFICATION_POLICY_H */
