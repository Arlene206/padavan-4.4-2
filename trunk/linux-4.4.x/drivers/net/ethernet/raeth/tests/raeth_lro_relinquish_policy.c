/* GNU89 regression tests for the bounded RAETH HW-LRO relinquish wait. */
#include <limits.h>
#include <stdio.h>

#include "raeth_lro_relinquish_policy.h"

int
main(void)
{
	unsigned long long start_ns;

	if (!raeth_lro_relinquish_ready(0U, 0x4U))
		return 1;
	if (raeth_lro_relinquish_ready(0x4U, 0x4U))
		return 2;
	if (raeth_lro_relinquish_timed_out(1000ULL, 1000ULL))
		return 3;
	if (raeth_lro_relinquish_timed_out(
		    1000ULL,
		    1000ULL + RAETH_LRO_RELINQUISH_TIMEOUT_NS - 1ULL))
		return 4;
	if (!raeth_lro_relinquish_timed_out(
		     1000ULL,
		     1000ULL + RAETH_LRO_RELINQUISH_TIMEOUT_NS))
		return 5;
	if (!raeth_lro_relinquish_timed_out(
		     1000ULL,
		     1000ULL + RAETH_LRO_RELINQUISH_TIMEOUT_NS + 1ULL))
		return 6;

	/* A 64-bit monotonic clock wrap must not extend the wait indefinitely. */
	start_ns = ULLONG_MAX - 10ULL;
	if (raeth_lro_relinquish_timed_out(
		    start_ns,
		    start_ns + RAETH_LRO_RELINQUISH_TIMEOUT_NS - 1ULL))
		return 7;
	if (!raeth_lro_relinquish_timed_out(
		     start_ns,
		     start_ns + RAETH_LRO_RELINQUISH_TIMEOUT_NS))
		return 8;

	puts("RAETH HW-LRO bounded relinquish policy: PASS");
	return 0;
}
