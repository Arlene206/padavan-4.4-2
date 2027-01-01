#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "apcli_wait_policy.h"

static int
test_wait_poll_count_matches_half_second_deadline(void)
{
	assert(rc_wan_apcli_wait_poll_count(-1) == 0);
	assert(rc_wan_apcli_wait_poll_count(0) == 0);
	assert(rc_wan_apcli_wait_poll_count(1) == 2);
	assert(rc_wan_apcli_wait_poll_count(3) == 6);
	assert(rc_wan_apcli_wait_poll_count(INT_MAX / 2) ==
	       (INT_MAX / 2) * 2);
	assert(rc_wan_apcli_wait_poll_count(INT_MAX / 2 + 1) == INT_MAX);
	assert(rc_wan_apcli_wait_poll_count(INT_MAX) == INT_MAX);
	return 0;
}

int
main(void)
{
	assert(test_wait_poll_count_matches_half_second_deadline() == 0);
	assert(rc_wan_apcli_wait_status(1) == 0);
	assert(rc_wan_apcli_wait_status(0) == ETIMEDOUT);

	errno = EACCES;
	assert(rc_wan_apcli_wait_status(-1) == EACCES);
	errno = 0;
	assert(rc_wan_apcli_wait_status(-1) == EIO);

	puts("WAN AP-client association, timeout and wait-error status: PASS");
	return 0;
}
