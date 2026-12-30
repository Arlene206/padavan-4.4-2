#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "manual_lan_resolver_policy.h"

static void
test_manual_lan_gateway_accepts_optional_and_unicast_values(void)
{
	int has_gateway = 7;

	assert(manual_lan_gateway_parse_status("", &has_gateway) == 0);
	assert(has_gateway == 0);
	assert(manual_lan_gateway_parse_status("0.0.0.0", &has_gateway) == 0);
	assert(has_gateway == 0);
	assert(manual_lan_gateway_parse_status("192.168.1.1", &has_gateway) == 0);
	assert(has_gateway == 1);
	assert(manual_lan_gateway_parse_status("169.254.10.1", &has_gateway) == 0);
	assert(has_gateway == 1);
}

static void
test_manual_lan_gateway_rejects_non_unicast_and_legacy_aliases(void)
{
	int has_gateway = 7;
	static const char *const invalid[] = {
		"127.0.0.1", "127.1", "0xC0A80101", "224.0.0.1",
		"240.0.0.1", "255.255.255.255", "192.168.1.256",
		"192.168.1.1junk", "192.168.1.1/24"
	};
	size_t i;

	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
		has_gateway = 7;
		assert(manual_lan_gateway_parse_status(invalid[i],
						       &has_gateway) == EINVAL);
		assert(has_gateway == 0);
	}
	assert(manual_lan_gateway_parse_status(NULL, &has_gateway) == EINVAL);
	assert(manual_lan_gateway_parse_status("192.168.1.1", NULL) == EINVAL);
}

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
test_loopback_route_add_error_survives_pid1_status_normalization(void)
{
	int route_status, operation_errno;

	/* init_loopback must capture the route API errno before diagnostics. */
	errno = 0;
	route_status = -1;
	errno = EHOSTUNREACH;
	operation_errno = errno;
	route_status = manual_lan_resolver_route_failure_errno(
		route_status, operation_errno);
	assert(route_status == EHOSTUNREACH);
	errno = route_status;
	assert(errno == EHOSTUNREACH);

	/* A positive route errno remains authoritative over stale errno. */
	assert(manual_lan_resolver_route_failure_errno(
		ENETUNREACH, EBUSY) == ENETUNREACH);
	/* A missing errno on a negative route result must remain fail-closed. */
	assert(manual_lan_resolver_route_failure_errno(-1, 0) == EIO);
}

static void
test_missing_errno_fails_closed(void)
{
	assert(manual_lan_resolver_route_failure_errno(-1, 0) == EIO);
}

int
main(void)
{
	test_manual_lan_gateway_accepts_optional_and_unicast_values();
	test_manual_lan_gateway_rejects_non_unicast_and_legacy_aliases();
	test_positive_route_status_is_authoritative();
	test_errno_is_preserved_for_minus_one_route_results();
	test_loopback_route_add_error_survives_pid1_status_normalization();
	test_missing_errno_fails_closed();
	puts("Manual LAN resolver route failure errno policy: PASS");
	return 0;
}
