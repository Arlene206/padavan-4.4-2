#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "detect_wan_udhcpc_policy.h"
#include "service_start_status.h"

static void
test_udhcpc_failure_errno_survives_diagnostics(void)
{
	int failure_errno;

	assert(detect_wan_udhcpc_failure_errno(-1, ENOSPC) == ENOSPC);
	assert(detect_wan_udhcpc_failure_errno(-1, 0) == EIO);
	assert(detect_wan_udhcpc_failure_errno(EACCES, ENOSPC) == EIO);
	assert(detect_wan_udhcpc_failure_errno(0, EBUSY) == EIO);

	/* Model logmessage() changing errno after the operation was captured. */
	failure_errno = detect_wan_udhcpc_failure_errno(-1, ENOSPC);
	errno = EACCES;
	rc_service_lifecycle_restore_errno(failure_errno);
	assert(errno == ENOSPC);
}

int
main(void)
{
	test_udhcpc_failure_errno_survives_diagnostics();
	assert(detect_wan_udhcpc_should_renew(PROCESS_PRESENCE_RUNNING) == 1);
	assert(detect_wan_udhcpc_should_renew(PROCESS_PRESENCE_ABSENT) == 0);
	errno = 0;
	assert(detect_wan_udhcpc_should_renew(PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(errno == EIO);
	errno = 0;
	assert(detect_wan_udhcpc_should_renew((enum process_presence)17) == -1);
	assert(errno == EIO);
	assert(strcmp(detect_wan_udhcpc_pidfile(0), "/var/run/udhcpc0.pid") == 0);
	assert(strcmp(detect_wan_udhcpc_pidfile(1), "/var/run/udhcpc_lan.pid") == 0);
	puts("WAN DHCP renewal tri-state policy: PASS");
	return 0;
}
