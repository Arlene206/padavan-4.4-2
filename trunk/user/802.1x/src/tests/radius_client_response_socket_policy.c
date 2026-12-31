#include <assert.h>
#include <stdio.h>

#include "../radius_client_response_socket_policy.h"

int
main(void)
{
	assert(radius_client_response_socket_matches(4, 4));
	assert(radius_client_response_socket_matches(0, 0));
	assert(!radius_client_response_socket_matches(4, 5));
	assert(!radius_client_response_socket_matches(-1, 4));
	assert(!radius_client_response_socket_matches(4, -1));
	assert(!radius_client_response_socket_matches(-1, -1));

	puts("802.1x RADIUS response socket isolation policy: PASS");
	return 0;
}
