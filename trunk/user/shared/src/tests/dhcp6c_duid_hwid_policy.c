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

static void test_expected_interface_probe_misses_are_ignored(void)
{
	assert(dhcp6c_duid_hwid_probe_errno(0, ENODEV) == 0);
	assert(dhcp6c_duid_hwid_probe_errno(0, ENXIO) == 0);
	assert(dhcp6c_duid_hwid_probe_errno(0, EOPNOTSUPP) == 0);
	assert(dhcp6c_duid_hwid_probe_errno(0, ENOTTY) == 0);
	assert(dhcp6c_duid_hwid_probe_errno(EACCES, ENODEV) == EACCES);
}

static void test_first_hard_interface_probe_error_is_preserved(void)
{
	assert(dhcp6c_duid_hwid_probe_errno(0, EACCES) == EACCES);
	assert(dhcp6c_duid_hwid_probe_errno(EACCES, EIO) == EACCES);
	assert(dhcp6c_duid_hwid_probe_errno(EPERM, EIO) == EPERM);
}

static void test_errno_less_interface_probe_failure_becomes_eio(void)
{
	assert(dhcp6c_duid_hwid_probe_errno(0, 0) == EIO);
	assert(dhcp6c_duid_hwid_probe_errno(EACCES, 0) == EACCES);
}

int main(void)
{
	test_nonempty_hardware_address_is_accepted();
	test_empty_interface_inventory_is_not_published_as_duid();
	test_hardware_inventory_errors_are_preserved();
	test_expected_interface_probe_misses_are_ignored();
	test_first_hard_interface_probe_error_is_preserved();
	test_errno_less_interface_probe_failure_becomes_eio();
	puts("DHCPv6 DUID hardware identity result and probe errno policy: PASS");
	return 0;
}
