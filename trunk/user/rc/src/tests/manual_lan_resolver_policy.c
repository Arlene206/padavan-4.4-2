#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "manual_lan_resolver_policy.h"

static void
test_positive_route_status_is_authoritative(void)
{
	assert(manual_lan_resolver_route_failure_errno(ENETUNREACH, EBUSY) ==
	       ENETUNREACH);
}

static void
test_errno_is_preserved_for_minus_one_route_results(void)
{
	assert(manual_lan_resolver_route_failure_errno(-1, EHOSTUNREACH) ==
	       EHOSTUNREACH);
}

static void
test_missing_errno_fails_closed(void)
{
	assert(manual_lan_resolver_route_failure_errno(-1, 0) == EIO);
}

int
main(void)
{
	test_positive_route_status_is_authoritative();
	test_errno_is_preserved_for_minus_one_route_results();
	test_missing_errno_fails_closed();
	puts("Manual LAN resolver route failure errno policy: PASS");
	return 0;
}
