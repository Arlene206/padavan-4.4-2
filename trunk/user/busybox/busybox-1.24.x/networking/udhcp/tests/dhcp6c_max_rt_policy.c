#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "dhcp6c_max_rt_policy.h"

static void
test_max_rt_value_range_and_defaults(void)
{
	assert(dhcp6c_max_rt_value_valid(60U));
	assert(dhcp6c_max_rt_value_valid(3600U));
	assert(dhcp6c_max_rt_value_valid(86400U));
	assert(!dhcp6c_max_rt_value_valid(0U));
	assert(!dhcp6c_max_rt_value_valid(59U));
	assert(!dhcp6c_max_rt_value_valid(86401U));
	assert(!dhcp6c_max_rt_value_valid(0xffffffffU));

	assert(dhcp6c_max_rt_resolve(0U) == 3600U);
	assert(dhcp6c_max_rt_resolve(59U) == 3600U);
	assert(dhcp6c_max_rt_resolve(86401U) == 3600U);
	assert(dhcp6c_max_rt_resolve(60U) == 60U);
	assert(dhcp6c_max_rt_resolve(86400U) == 86400U);

	assert(dhcp6c_max_rt_milliseconds(0U) == 3600000UL);
	assert(dhcp6c_max_rt_milliseconds(60U) == 60000UL);
	assert(dhcp6c_max_rt_milliseconds(86400U) == 86400000UL);
}

static void
test_only_matching_exchange_requests_max_rt_option(void)
{
	assert(dhcp6c_max_rt_request_option(1, 1, 2) == DHCP6C_SOL_MAX_RT_OPTION);
	assert(dhcp6c_max_rt_request_option(2, 1, 2) == DHCP6C_INF_MAX_RT_OPTION);
	assert(dhcp6c_max_rt_request_option(3, 1, 2) == 0);
	assert(dhcp6c_max_rt_request_option(0, 1, 2) == 0);
}

int
main(void)
{
	test_max_rt_value_range_and_defaults();
	test_only_matching_exchange_requests_max_rt_option();
	puts("DHCPv6 SOL_MAX_RT/INF_MAX_RT negotiation policy: PASS");
	return 0;
}
