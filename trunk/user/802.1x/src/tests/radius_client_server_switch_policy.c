#include <assert.h>
#include <stdio.h>
#include "../radius_client_server_switch_policy.h"

struct hostapd_radius_server {
	int marker;
};

int
main(void)
{
	struct hostapd_radius_server primary, backup;

	assert(radius_client_server_after_connect(&backup, &primary, 0) == &primary);
	assert(radius_client_server_after_connect(&backup, &primary, -1) == &backup);
	assert(radius_client_server_after_connect(NULL, &primary, -1) == NULL);
	assert(radius_client_server_after_connect(&backup, NULL, 0) == NULL);

	puts("802.1x RADIUS failover commit policy: PASS");
	return 0;
}
