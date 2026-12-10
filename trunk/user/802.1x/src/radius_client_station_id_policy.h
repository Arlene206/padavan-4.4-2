#ifndef RADIUS_CLIENT_STATION_ID_POLICY_H
#define RADIUS_CLIENT_STATION_ID_POLICY_H

/*
 * A RADIUS Identifier is only unique among outstanding requests. Correlate
 * it with the originating BSS to prevent stale/equal IDs crossing stations.
 */
static inline int
radius_client_station_request_matches(int station_identifier,
                                       unsigned int station_apidx,
                                       unsigned int request_identifier,
                                       unsigned int request_apidx)
{
	return station_identifier >= 0 &&
		(unsigned int)station_identifier == request_identifier &&
		station_apidx == request_apidx;
}

#endif /* RADIUS_CLIENT_STATION_ID_POLICY_H */
