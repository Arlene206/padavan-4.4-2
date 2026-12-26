#ifndef WAN_DEFERRED_RECONNECT_POLICY_H
#define WAN_DEFERRED_RECONNECT_POLICY_H

#include <errno.h>
#include <limits.h>

typedef int (*wan_deferred_reconnect_publish_fn)(void *context,
                                                  const char *name,
                                                  long value);

static inline int
wan_deferred_reconnect_publish(wan_deferred_reconnect_publish_fn publish,
                               void *context, long deadline)
{
	if (!publish)
		return EINVAL;
	if (deadline < 0)
		return EINVAL;
	if (deadline > INT_MAX)
		return EOVERFLOW;
	return publish(context, "deferred_wanup_t", deadline);
}

static inline int
wan_deferred_reconnect_clear(wan_deferred_reconnect_publish_fn publish,
                             void *context)
{
	return wan_deferred_reconnect_publish(publish, context, 0);
}

/*
 * watchdog.c reads deferred_wanup_t through nvram_get_int(). Keep the
 * published deadline in that same positive signed-int domain and reject
 * overflow instead of invoking signed-overflow UB or silently truncating.
 */
static inline int
wan_deferred_reconnect_schedule(long now, long delay,
                                wan_deferred_reconnect_publish_fn publish,
                                void *context)
{
	if (!publish)
		return EINVAL;
	if (now < 0 || delay <= 0)
		return EINVAL;
	if (delay > INT_MAX || now > (long)INT_MAX - delay)
		return EOVERFLOW;
	return wan_deferred_reconnect_publish(publish, context, now + delay);
}

/*
 * The rc notify queue may retain a duplicate deferred-connect event after
 * the original request has already been consumed. Treat a cleared/future
 * deadline as stale, and reject invalid negative clock/NVRAM values.
 */
static inline int
wan_deferred_reconnect_deadline_due(long deadline, long now, int *due)
{
	if (!due)
		return EINVAL;
	*due = 0;
	if (deadline < 0 || now < 0)
		return EINVAL;
	*due = deadline > 0 && deadline <= now;
	return 0;
}


/*
 * A delayed notify_rc event may outlive the router-mode transition that
 * queued it. Never let that stale event start WAN in AP mode. AP mode consumes
 * the request; an unreadable or malformed mode preserves it for a safe retry.
 */
static inline int
wan_deferred_reconnect_mode_action(int mode_status, int is_ap_mode,
                                   int *start_wan, int *clear_deadline)
{
	if (!start_wan || !clear_deadline)
		return EINVAL;
	*start_wan = 0;
	*clear_deadline = 0;
	if (mode_status != 0)
		return mode_status;
	if (is_ap_mode != 0 && is_ap_mode != 1)
		return EINVAL;
	if (is_ap_mode)
		*clear_deadline = 1;
	else
		*start_wan = 1;
	return 0;
}

/*
 * Only the exact effective-uid-owned /sbin/rc callback symlink proves that
 * start_wan has published its callback namespace. An arbitrary object at the
 * predictable /tmp pathname is a conflict, not evidence that WAN is active.
 *
 * ppp_callback_link_state_with() returns 1 for the exact link, 0 when absent,
 * and -1 for an unsafe object or filesystem error.
 */
static inline int
wan_deferred_reconnect_callback_ready(int link_state, int link_errno,
                                      int *callback_ready)
{
	if (!callback_ready)
		return EINVAL;
	*callback_ready = 0;
	if (link_state == 0)
		return 0;
	if (link_state == 1) {
		*callback_ready = 1;
		return 0;
	}
	if (link_state == -1)
		return link_errno > 0 ? link_errno : EIO;
	return EIO;
}

#endif
