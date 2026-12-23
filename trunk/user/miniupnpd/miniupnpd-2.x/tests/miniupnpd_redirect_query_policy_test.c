#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../miniupnpd_redirect_query_policy.h"

static void
test_port_probe_is_three_state(void)
{
	assert(miniupnpd_port_probe_status(-1) == MINIUPNPD_PORT_PROBE_UNKNOWN);
	assert(miniupnpd_port_probe_status(-17) == MINIUPNPD_PORT_PROBE_UNKNOWN);
	assert(miniupnpd_port_probe_status(0) == MINIUPNPD_PORT_PROBE_AVAILABLE);
	assert(miniupnpd_port_probe_status(1) == MINIUPNPD_PORT_PROBE_OCCUPIED);
	assert(miniupnpd_port_probe_status(9) == MINIUPNPD_PORT_PROBE_OCCUPIED);
}

static void
test_lookup_miss_is_distinct_from_backend_failure(void)
{
	assert(!miniupnpd_redirect_query_is_backend_error(0, 0));
	assert(!miniupnpd_redirect_query_is_backend_error(0, EIO));
	assert(!miniupnpd_redirect_query_is_backend_error(-1, 0));
	assert(!miniupnpd_redirect_query_is_backend_error(-1, ENOENT));
	assert(miniupnpd_redirect_query_is_backend_error(-1, EIO));
	assert(miniupnpd_redirect_query_is_backend_error(-1, EACCES));
	assert(!miniupnpd_redirect_query_is_backend_error(1, EIO));
}

int
main(void)
{
	test_port_probe_is_three_state();
	test_lookup_miss_is_distinct_from_backend_failure();
	puts("MiniUPnP redirect query fail-closed policy: PASS");
	return 0;
}
