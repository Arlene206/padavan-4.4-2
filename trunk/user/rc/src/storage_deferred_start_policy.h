#ifndef PADAVAN_STORAGE_DEFERRED_START_POLICY_H
#define PADAVAN_STORAGE_DEFERRED_START_POLICY_H

#include <errno.h>

static inline int
storage_deferred_start_dispatch_status(int unplug_read_status,
				       int unplug_pending,
				       int hotplug_read_status,
				       int hotplug_pending,
				       int optware_read_status,
				       int optware_pending,
				       int worker_result_pending,
				       int *should_start)
{
	if (!should_start)
		return EINVAL;
	*should_start = 0;
	if (unplug_read_status != 0)
		return unplug_read_status > 0 ? unplug_read_status : EIO;
	if (hotplug_read_status != 0)
		return hotplug_read_status > 0 ? hotplug_read_status : EIO;
	if (optware_read_status != 0)
		return optware_read_status > 0 ? optware_read_status : EIO;
	*should_start = !unplug_pending &&
		(hotplug_pending || optware_pending || worker_result_pending);
	return 0;
}

/*
 * Retain successful cleanup completion while its NVRAM marker clear is retried.
 * Do not repeat the eject operation unless the cleanup itself failed.
 */
static inline int
storage_deferred_event_action_should_run(int event_pending,
					 int action_ack_pending)
{
	return event_pending && !action_ack_pending;
}

static inline int
storage_deferred_event_ack_status(int event_pending, int action_status,
				  int marker_status, int *action_ack_pending)
{
	if (!action_ack_pending)
		return EINVAL;
	if (!event_pending) {
		*action_ack_pending = 0;
		return 0;
	}
	if (action_status != 0) {
		*action_ack_pending = 0;
		return action_status > 0 ? action_status : EIO;
	}
	if (marker_status == 0) {
		*action_ack_pending = 0;
		return 0;
	}
	*action_ack_pending = 1;
	return marker_status > 0 ? marker_status : EIO;
}

/*
 * A failed NVRAM retry-marker write must fall back to PID 1's in-memory
 * deferred-event queue. Treat that fallback as recovery only when it queued
 * successfully; otherwise report the original marker error.
 */
static inline int
storage_deferred_retry_queue_status(int marker_result, int marker_errno,
				    int queue_status)
{
	if (marker_result == 0 || queue_status == 0)
		return 0;
	return marker_errno > 0 ? marker_errno :
		(marker_result > 0 ? marker_result : EIO);
}

/* Queue a PID 1 retry when rollback was deferred or its synchronous start failed. */
static inline int
storage_stop_failure_rollback_retry_required(int deferred_to_pid1,
					     int rollback_start_status)
{
	return deferred_to_pid1 || rollback_start_status != 0;
}

/*
 * Bridge-bound storage services depend on LAN readiness owned by PID 1.
 * Short-lived RC applets must defer both successful-eject restarts and
 * failed-stop rollback starts rather than trusting process-local readiness.
 */
static inline int
storage_start_apps_defer_to_pid1(int process_id)
{
	return process_id != 1;
}

#endif /* PADAVAN_STORAGE_DEFERRED_START_POLICY_H */
