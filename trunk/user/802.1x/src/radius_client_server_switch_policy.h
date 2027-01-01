#ifndef RADIUS_CLIENT_SERVER_SWITCH_POLICY_H
#define RADIUS_CLIENT_SERVER_SWITCH_POLICY_H

#include <time.h>

struct hostapd_radius_server;

/*
 * Keep the configured active server unchanged unless connect() succeeded.
 * A failed attempt must leave failover state available for the next timer.
 */
static inline struct hostapd_radius_server *
radius_client_server_after_connect(struct hostapd_radius_server *current,
                                   struct hostapd_radius_server *requested,
                                   int connect_result)
{
	return connect_result == 0 ? requested : current;
}

/*
 * Queue entries belong to a BSS in MULTIPLE_RADIUS builds. A server switch
 * must not reset or discard another BSS's requests merely because the retry
 * timer itself is shared by the client instance.
 */
typedef enum {
	RADIUS_CLIENT_SERVER_QUEUE_KEEP = 0,
	RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY,
	RADIUS_CLIENT_SERVER_QUEUE_DROP,
	RADIUS_CLIENT_SERVER_QUEUE_INVALID
} RadiusClientServerQueueAction;

static inline RadiusClientServerQueueAction
radius_client_server_queue_action(unsigned int request_apidx,
                                  unsigned int server_apidx,
                                  int multiple_radius,
                                  int secret_changed)
{
	if ((multiple_radius != 0 && multiple_radius != 1) ||
	    (secret_changed != 0 && secret_changed != 1))
		return RADIUS_CLIENT_SERVER_QUEUE_INVALID;

	if (multiple_radius && request_apidx != server_apidx)
		return RADIUS_CLIENT_SERVER_QUEUE_KEEP;

	return secret_changed ? RADIUS_CLIENT_SERVER_QUEUE_DROP :
		RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY;
}

/*
 * A server switch restarts the affected BSS's backoff window. Express the
 * next timeout from the switch time, not from the request's old first_try.
 */
static inline time_t
radius_client_server_queue_retry_deadline(time_t switch_time,
                                          unsigned int first_wait)
{
	return switch_time + (time_t)first_wait;
}

#endif /* RADIUS_CLIENT_SERVER_SWITCH_POLICY_H */
