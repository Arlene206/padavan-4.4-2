#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "wan6_dhcp_flags_policy.h"

static void
test_accepts_two_boolean_flags_for_lease_callbacks(void)
{
	int flags[] = { 0, 1 };

	assert(wan6_dhcp_flags_validate(flags, 2) == 0);
	assert(flags[0] == 0);
	assert(flags[1] == 1);
}

static void
test_accepts_three_boolean_flags_for_client_start(void)
{
	int flags[] = { 1, 0, 1 };

	assert(wan6_dhcp_flags_validate(flags, 3) == 0);
	assert(flags[0] == 1);
	assert(flags[1] == 0);
	assert(flags[2] == 1);
}

static void
test_rejects_non_boolean_flags_and_clears_the_snapshot(void)
{
	static const int invalid_values[] = { -1, 2, INT_MIN, INT_MAX };
	unsigned int invalid_index, flag_index;

	for (invalid_index = 0;
	     invalid_index < sizeof(invalid_values) / sizeof(invalid_values[0]);
	     ++invalid_index) {
		for (flag_index = 0; flag_index < 3; ++flag_index) {
			int flags[] = { 1, 1, 1 };

			flags[flag_index] = invalid_values[invalid_index];
			assert(wan6_dhcp_flags_validate(flags, 3) == EINVAL);
			assert(flags[0] == 0);
			assert(flags[1] == 0);
			assert(flags[2] == 0);
		}
	}
}

static void
test_rejects_invalid_arguments_without_mutation(void)
{
	int flags[] = { 1, 1, 1 };

	assert(wan6_dhcp_flags_validate(NULL, 2) == EINVAL);
	assert(wan6_dhcp_flags_validate(flags, 0) == EINVAL);
	assert(wan6_dhcp_flags_validate(flags, 4) == EINVAL);
	assert(flags[0] == 1 && flags[1] == 1 && flags[2] == 1);
}

int
main(void)
{
	test_accepts_two_boolean_flags_for_lease_callbacks();
	test_accepts_three_boolean_flags_for_client_start();
	test_rejects_non_boolean_flags_and_clears_the_snapshot();
	test_rejects_invalid_arguments_without_mutation();
	puts("WAN DHCPv6 boolean autoconfiguration flag regression: PASS");
	return 0;
}
