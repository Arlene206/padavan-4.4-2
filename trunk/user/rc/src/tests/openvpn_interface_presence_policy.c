#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "openvpn_interface_presence_policy.h"

static void
expect_presence(int ifindex, int probe_errno, int expected_status,
		int expected_present)
{
	int present = 9;
	int status;

	status = openvpn_interface_presence_status(
		ifindex, probe_errno, &present);
	assert(status == expected_status);
	assert(present == expected_present);
}

static void
test_existing_interface_stays_present(void)
{
	expect_presence(27, EACCES, 0, 1);
	expect_presence(1, ENODEV, 0, 1);
}

static void
test_enodev_and_enxio_are_confirmed_absence(void)
{
	expect_presence(-1, ENODEV, 0, 0);
	expect_presence(-1, ENXIO, 0, 0);
}

static void
test_permission_and_io_errors_fail_closed(void)
{
	expect_presence(-1, EACCES, EACCES, 0);
	expect_presence(-1, EPERM, EPERM, 0);
	expect_presence(-1, EIO, EIO, 0);
	expect_presence(-1, EINTR, EINTR, 0);
}

static void
test_zero_index_and_errno_less_failure_are_unknown(void)
{
	expect_presence(0, 0, EIO, 0);
	expect_presence(0, ENODEV, EIO, 0);
	expect_presence(-1, 0, EIO, 0);
}

static void
test_missing_output_is_rejected(void)
{
	assert(openvpn_interface_presence_status(4, 0, NULL) == EINVAL);
}

int
main(void)
{
	test_existing_interface_stays_present();
	test_enodev_and_enxio_are_confirmed_absence();
	test_permission_and_io_errors_fail_closed();
	test_zero_index_and_errno_less_failure_are_unknown();
	test_missing_output_is_rejected();

	puts("OpenVPN TUN/TAP tri-state interface-presence policy: PASS");
	return 0;
}
