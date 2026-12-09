#include <assert.h>
#include <stdio.h>

#include "../radius_client_packet_debug_policy.h"

int
main(void)
{
	assert(radius_client_packet_debug_length(-1, 24) == 0);
	assert(radius_client_packet_debug_length(0, 24) == 0);
	assert(radius_client_packet_debug_length(1, 24) == 1);
	assert(radius_client_packet_debug_length(23, 24) == 23);
	assert(radius_client_packet_debug_length(24, 24) == 24);
	assert(radius_client_packet_debug_length(3000, 24) == 24);
	assert(radius_client_packet_debug_length(24, 0) == 0);
	assert(radius_client_packet_debug_length(24, -1) == 0);
	puts("802.1x RADIUS UDP debug prefix bounds regression: PASS");
	return 0;
}
