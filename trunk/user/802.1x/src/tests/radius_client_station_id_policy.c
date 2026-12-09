#include <assert.h>
#include <stdio.h>

#include "../radius_client_station_id_policy.h"

int
main(void)
{
	assert(radius_client_station_request_matches(7, 0, 7, 0));
	assert(radius_client_station_request_matches(255, 7, 255, 7));
	assert(!radius_client_station_request_matches(7, 0, 8, 0));
	assert(!radius_client_station_request_matches(7, 0, 7, 1));
	assert(!radius_client_station_request_matches(-1, 0, 7, 0));
	assert(!radius_client_station_request_matches(7, 1, 7, 0));

	puts("802.1x RADIUS station identifier/BSS correlation policy: PASS");
	return 0;
}
