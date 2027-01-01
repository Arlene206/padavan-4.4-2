#ifndef RADIUS_CLIENT_PRIMARY_RETRY_POLICY_H
#define RADIUS_CLIENT_PRIMARY_RETRY_POLICY_H

/*
 * Primary-server failback is meaningful only when it is enabled and at
 * least one authentication socket is ready. This deliberately does not
 * depend on whether the radius_client_data allocation is new or reused:
 * Radius_client_clear() cancels the timer during configuration reloads.
 */
static inline int
radius_client_primary_retry_schedule_required(int retry_interval,
					       int ready_sock_count)
{
	return retry_interval != 0 && ready_sock_count > 0;
}

#endif
