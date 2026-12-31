#ifndef MINIUPNPD_EVENT_SUBSCRIPTION_POLICY_H
#define MINIUPNPD_EVENT_SUBSCRIPTION_POLICY_H

#include <stddef.h>
#include <sys/time.h>
#include <time.h>

/*
 * Event subscriptions own heap state and a notification socket. Keep an
 * explicit ceiling so repeated LAN SUBSCRIBE requests cannot exhaust the
 * daemon's memory and file descriptors.
 */
#define MINIUPNPD_EVENT_MAX_SUBSCRIBERS 32U

static inline int
miniupnpd_event_subscriber_has_capacity(size_t current_count)
{
	return current_count < MINIUPNPD_EVENT_MAX_SUBSCRIBERS;
}


#define MINIUPNPD_EVENT_NOTIFY_TIMEOUT_SECONDS 3

static inline int
miniupnpd_event_notify_deadline_expired(time_t now, time_t deadline)
{
	return now < (time_t)0 ||
	       (deadline > (time_t)0 && now >= deadline);
}

/* Ensure select() wakes no later than an active callback deadline. */
static inline void
miniupnpd_event_notify_limit_select_timeout(struct timeval *timeout,
                                             time_t now, time_t deadline)
{
	time_t remaining;

	if (!timeout || deadline <= (time_t)0)
		return;
	if (miniupnpd_event_notify_deadline_expired(now, deadline)) {
		timeout->tv_sec = 0;
		timeout->tv_usec = 0;
		return;
	}
	remaining = deadline - now;
	if (timeout->tv_sec < 0 ||
	    (time_t)timeout->tv_sec > remaining ||
	    ((time_t)timeout->tv_sec == remaining && timeout->tv_usec > 0)) {
		timeout->tv_sec = (long)remaining;
		timeout->tv_usec = 0;
	}
}

/*
 * Do not expire a subscriber when time() cannot provide a valid wall-clock
 * value. This path frees subscriber state, so a failure sentinel must never
 * be interpreted as a very large unsigned timestamp.
 */
static inline int
miniupnpd_event_subscription_deadline_expired(time_t now, time_t deadline)
{
	return now != (time_t)-1 && now >= (time_t)0 &&
	       deadline > (time_t)0 && now > deadline;
}

#endif /* MINIUPNPD_EVENT_SUBSCRIPTION_POLICY_H */
