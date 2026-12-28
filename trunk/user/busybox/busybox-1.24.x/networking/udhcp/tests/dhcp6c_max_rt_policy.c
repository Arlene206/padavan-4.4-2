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
test_max_rt_options_are_restricted_to_valid_message_types(void)
{
	const int advertise = 1;
	const int reply = 2;
	const int solicit = 3;
	const int information_request = 4;

	assert(dhcp6c_max_rt_message_allowed(DHCP6C_SOL_MAX_RT_OPTION,
	    advertise, advertise, reply));
	assert(dhcp6c_max_rt_message_allowed(DHCP6C_SOL_MAX_RT_OPTION,
	    reply, advertise, reply));
	assert(!dhcp6c_max_rt_message_allowed(DHCP6C_SOL_MAX_RT_OPTION,
	    solicit, advertise, reply));
	assert(!dhcp6c_max_rt_message_allowed(DHCP6C_SOL_MAX_RT_OPTION,
	    information_request, advertise, reply));

	assert(dhcp6c_max_rt_message_allowed(DHCP6C_INF_MAX_RT_OPTION,
	    reply, advertise, reply));
	assert(!dhcp6c_max_rt_message_allowed(DHCP6C_INF_MAX_RT_OPTION,
	    advertise, advertise, reply));
	assert(!dhcp6c_max_rt_message_allowed(DHCP6C_INF_MAX_RT_OPTION,
	    solicit, advertise, reply));
	assert(!dhcp6c_max_rt_message_allowed(DHCP6C_INF_MAX_RT_OPTION,
	    information_request, advertise, reply));
	assert(!dhcp6c_max_rt_message_allowed(999, reply, advertise, reply));
}

static void
test_server_override_is_persisted_and_applied_only_to_matching_exchange(void)
{
	uint32_t configured_seconds = 0U;
	long active_max_retrans_time = 12345L;

	assert(dhcp6c_max_rt_apply(&configured_seconds,
	    &active_max_retrans_time, 60U, 1));
	assert(configured_seconds == 60U);
	assert(active_max_retrans_time == 60000L);

	/* A valid option persists even when another event is currently active. */
	assert(dhcp6c_max_rt_apply(&configured_seconds,
	    &active_max_retrans_time, 7200U, 0));
	assert(configured_seconds == 7200U);
	assert(active_max_retrans_time == 60000L);

	/* Invalid options neither replace the persistent value nor active cap. */
	assert(!dhcp6c_max_rt_apply(&configured_seconds,
	    &active_max_retrans_time, 59U, 1));
	assert(configured_seconds == 7200U);
	assert(active_max_retrans_time == 60000L);
	assert(!dhcp6c_max_rt_apply(&configured_seconds,
	    &active_max_retrans_time, 86401U, 1));
	assert(configured_seconds == 7200U);
	assert(active_max_retrans_time == 60000L);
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
	test_max_rt_options_are_restricted_to_valid_message_types();
		test_server_override_is_persisted_and_applied_only_to_matching_exchange();
	test_only_matching_exchange_requests_max_rt_option();
	puts("DHCPv6 SOL_MAX_RT/INF_MAX_RT negotiation policy: PASS");
	return 0;
}
