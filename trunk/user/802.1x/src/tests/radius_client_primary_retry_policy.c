#include <assert.h>
#include <stdio.h>

#include "../radius_client_primary_retry_policy.h"

int
main(void)
{
	assert(radius_client_primary_retry_schedule_required(30, 1) == 1);
	assert(radius_client_primary_retry_schedule_required(30, 4) == 1);
	assert(radius_client_primary_retry_schedule_required(30, 0) == 0);
	assert(radius_client_primary_retry_schedule_required(0, 1) == 0);
	assert(radius_client_primary_retry_schedule_required(0, 0) == 0);

	puts("802.1x RADIUS primary server retry scheduling policy: PASS");
	return 0;
}
