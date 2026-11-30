#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../dhcp6c_duid_hwid_policy.h"

static void test_nonempty_hardware_address_is_accepted(void)
{
	assert(dhcp6c_duid_hwid_status(1, EIO) == 0);
	assert(dhcp6c_duid_hwid_status(6, EIO) == 0);
}

static void test_empty_interface_inventory_is_not_published_as_duid(void)
{
	assert(dhcp6c_duid_hwid_status(0, 0) == ENODEV);
	/* Stale errno from a skipped interface ioctl must not mask no-device. */
	assert(dhcp6c_duid_hwid_status(0, EACCES) == ENODEV);
}

static void test_hardware_inventory_errors_are_preserved(void)
{
	assert(dhcp6c_duid_hwid_status(-1, EACCES) == EACCES);
	assert(dhcp6c_duid_hwid_status(-1, 0) == EIO);
}

int main(void)
{
	test_nonempty_hardware_address_is_accepted();
	test_empty_interface_inventory_is_not_published_as_duid();
	test_hardware_inventory_errors_are_preserved();
	puts("DHCPv6 DUID hardware identity result policy: PASS");
	return 0;
}
