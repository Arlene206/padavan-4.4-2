#include <assert.h>
#include <stdio.h>

#include "procps_pidlist_policy.h"

static void
test_scan_error_is_not_an_empty_result(void)
{
	pid_t empty[] = { 0 };
	pid_t matches[] = { 123, 456, 0 };

	assert(procps_pidlist_result(NULL) == PROCPS_PIDLIST_SCAN_ERROR);
	assert(procps_pidlist_result(empty) == PROCPS_PIDLIST_EMPTY);
	assert(procps_pidlist_result(matches) == PROCPS_PIDLIST_FOUND);
}

int
main(void)
{
	test_scan_error_is_not_an_empty_result();
	puts("BusyBox find_pid_by_name nullable result regression: PASS");
	return 0;
}
