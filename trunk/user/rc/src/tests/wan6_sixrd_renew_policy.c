#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../wan6_sixrd_renew_policy.h"

static void
test_identical_tuple_does_not_rebind(void)
{
	int changed = -1;

	assert(wan6_sixrd_dhcp_option_changed(
		"2001:db8:1200::/40", "8", "192.0.2.1",
		"2001:db8:1200::/40", "8", "192.0.2.1", &changed) == 0);
	assert(changed == 0);
}

static void
test_each_tuple_component_triggers_rebind(void)
{
	int changed = 0;

	assert(wan6_sixrd_dhcp_option_changed(
		"2001:db8:1300::/40", "8", "192.0.2.1",
		"2001:db8:1200::/40", "8", "192.0.2.1", &changed) == 0);
	assert(changed == 1);

	changed = 0;
	assert(wan6_sixrd_dhcp_option_changed(
		"2001:db8:1200::/40", "12", "192.0.2.1",
		"2001:db8:1200::/40", "8", "192.0.2.1", &changed) == 0);
	assert(changed == 1);

	changed = 0;
	assert(wan6_sixrd_dhcp_option_changed(
		"2001:db8:1200::/40", "8", "198.51.100.9",
		"2001:db8:1200::/40", "8", "192.0.2.1", &changed) == 0);
	assert(changed == 1);
}

static void
test_empty_previous_tuple_triggers_initial_bind(void)
{
	int changed = 0;

	assert(wan6_sixrd_dhcp_option_changed(
		"2001:db8:1200::/40", "8", "192.0.2.1",
		"", "", "", &changed) == 0);
	assert(changed == 1);
}

static void
test_invalid_arguments_fail_without_claiming_change(void)
{
	int changed = 1;

	assert(wan6_sixrd_dhcp_option_changed(
		NULL, "8", "192.0.2.1", "", "", "", &changed) == EINVAL);
	assert(changed == 0);
	assert(wan6_sixrd_dhcp_option_changed(
		"2001:db8::/32", "8", "192.0.2.1", "", "", "", NULL) == EINVAL);
}

int
main(void)
{
	test_identical_tuple_does_not_rebind();
	test_each_tuple_component_triggers_rebind();
	test_empty_previous_tuple_triggers_initial_bind();
	test_invalid_arguments_fail_without_claiming_change();
	puts("WAN DHCP 6rd renewal option-change regression: PASS");
	return 0;
}
