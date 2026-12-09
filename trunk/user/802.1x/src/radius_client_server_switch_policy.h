#ifndef RADIUS_CLIENT_SERVER_SWITCH_POLICY_H
#define RADIUS_CLIENT_SERVER_SWITCH_POLICY_H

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

#endif /* RADIUS_CLIENT_SERVER_SWITCH_POLICY_H */
