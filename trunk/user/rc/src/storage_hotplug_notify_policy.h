#ifndef __STORAGE_HOTPLUG_NOTIFY_POLICY_H__
#define __STORAGE_HOTPLUG_NOTIFY_POLICY_H__

#include <errno.h>

/* A successful hotplug operation is complete only after PID 1 accepted its event. */
static inline int
storage_hotplug_completion_status(int operation_status, int notification_status)
{
	return (operation_status == 0 && notification_status == 0) ? 0 : 1;
}

typedef int (*storage_hotplug_notify_fn)(const char *event_name,
					    void *context);

typedef struct {
	int initial_status;
	int retry_status;
	int retry_attempted;
} storage_hotplug_notification_result_t;

/*
 * mdev does not propagate a configured helper's exit status. Retry a failed
 * notification here while the event context is still available. PID 1 callers
 * schedule an alarm-backed retry; short-lived callers get one queue retry.
 */
static inline int
storage_hotplug_notify_with_retry(const char *event_name,
				  storage_hotplug_notify_fn notify_once,
				  storage_hotplug_notify_fn schedule_retry,
				  void *context,
				  storage_hotplug_notification_result_t *result)
{
	if (!event_name || !event_name[0] || !notify_once ||
	    !schedule_retry || !result) {
		errno = EINVAL;
		return EINVAL;
	}

	result->initial_status = notify_once(event_name, context);
	result->retry_attempted = (result->initial_status != 0);
	result->retry_status = 0;
	if (!result->retry_attempted)
		return 0;

	result->retry_status = schedule_retry(event_name, context);
	if (result->retry_status == 0)
		return 0;
	return result->retry_status;
}


/*
 * A completed firmware rollback must wake PID 1 to restart storage apps even
 * if every original mount survived and no per-device ADD was replayed. Never
 * queue that start event when mount restoration itself failed.
 */
static inline int
storage_hotplug_notify_after_restore(int restore_status,
				     const char *event_name,
				     storage_hotplug_notify_fn notify,
				     void *context)
{
	if (restore_status != 0)
		return restore_status;
	if (!event_name || !event_name[0] || !notify) {
		errno = EINVAL;
		return EINVAL;
	}
	return notify(event_name, context);
}

#endif
