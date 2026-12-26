#ifndef RADIUS_CLIENT_RETRY_TIMER_POLICY_H
#define RADIUS_CLIENT_RETRY_TIMER_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <time.h>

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


/*
 * Rebuild the single retransmission timeout after response callbacks mutate
 * the pending queue. A callback may send a new request while the matched
 * request is detached, so a pre-existing timeout must be cancelled even
 * when a new request has already registered another one.
 */
typedef int (*radius_client_retry_timeout_cancel_fn)(void *context);
typedef int (*radius_client_retry_timeout_register_fn)(unsigned int delay,
                                                        void *context);

static inline int
radius_client_retry_timer_reschedule_with(
	int pending_queue, unsigned int delay,
	radius_client_retry_timeout_cancel_fn cancel_timeout,
	radius_client_retry_timeout_register_fn register_timeout,
	void *context)
{
	if ((pending_queue != 0 && pending_queue != 1) ||
	    cancel_timeout == NULL || register_timeout == NULL) {
		errno = EINVAL;
		return -1;
	}

	if (cancel_timeout(context) < 0) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	if (!pending_queue)
		return 0;

	return register_timeout(delay, context);
}

/*
 * POSIX time() reports failure with (time_t)-1. Retry logic must not
 * calculate deadlines from an invalid wall-clock value.
 */
static inline int
radius_client_retry_clock_read_succeeded(time_t result)
{
	return result != (time_t)-1;
}

#endif
