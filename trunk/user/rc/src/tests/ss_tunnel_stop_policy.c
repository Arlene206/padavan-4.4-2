#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "ss_tunnel_stop_policy.h"

int
main(void)
{
	assert(ss_tunnel_missing_helper_stop_status(
		       PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(ss_tunnel_missing_helper_stop_status(
		       PROCESS_PRESENCE_RUNNING, 0) == EBUSY);
	assert(ss_tunnel_missing_helper_stop_status(
		       PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(ss_tunnel_missing_helper_stop_status(
		       PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(ss_tunnel_missing_helper_stop_status(
		       (enum process_presence)99, 0) == EIO);

	puts("Missing-helper legacy Shadowsocks tunnel stop policy: PASS");
	return 0;
}
