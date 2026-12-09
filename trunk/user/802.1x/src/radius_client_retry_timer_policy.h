#ifndef RADIUS_CLIENT_RETRY_TIMER_POLICY_H
#define RADIUS_CLIENT_RETRY_TIMER_POLICY_H

#include <stddef.h>

enum radius_client_retry_schedule_action {
	RADIUS_CLIENT_RETRY_SCHEDULE_KEEP = 0,
	RADIUS_CLIENT_RETRY_SCHEDULE_DROP_NEW = 1,
	RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING = 2
};

/*
 * Do not retain packets when the event loop has no timer to service them.
 * On the first scheduling failure, discard only the new request. If a
 * periodic reschedule fails, the entire pending queue has become
 * unretriable and must be released.
 */
static inline enum radius_client_retry_schedule_action
radius_client_retry_schedule_action(int schedule_status, int pending_queue)
{
	if (schedule_status == 0)
		return RADIUS_CLIENT_RETRY_SCHEDULE_KEEP;
	return pending_queue ? RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING :
		RADIUS_CLIENT_RETRY_SCHEDULE_DROP_NEW;
}

/*
 * Keep the retransmit-list count synchronized whenever an entry is unlinked.
 * Saturate at zero so a pre-existing inconsistent counter cannot underflow.
 */
static inline size_t
radius_client_pending_count_after_remove(size_t pending_count)
{
	return pending_count > 0 ? pending_count - 1 : 0;
}

#endif
