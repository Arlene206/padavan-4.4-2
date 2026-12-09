#include <assert.h>
#include <stdio.h>

#include "../radius_client_retry_timer_policy.h"

int
main(void)
{
	assert(radius_client_retry_schedule_action(0, 0) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_KEEP);
	assert(radius_client_retry_schedule_action(0, 1) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_KEEP);
	assert(radius_client_retry_schedule_action(-1, 0) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_DROP_NEW);
	assert(radius_client_retry_schedule_action(-1, 1) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING);
	puts("802.1x RADIUS retry timer allocation-failure policy: PASS");
	return 0;
}
