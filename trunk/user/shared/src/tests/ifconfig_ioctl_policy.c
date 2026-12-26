#include "ifconfig_ioctl_policy.h"

#include <assert.h>
#include <stdio.h>

static void
test_ifconfig_ioctl_status_preserves_legacy_result(void)
{
	assert(netutils_ifconfig_ioctl_status(0, 0) == 0);
	assert(netutils_ifconfig_ioctl_status(1, EACCES) == 0);
	assert(netutils_ifconfig_ioctl_status(-1, EACCES) == EACCES);
	assert(netutils_ifconfig_ioctl_status(-1, ENODEV) == ENODEV);
	assert(netutils_ifconfig_ioctl_status(-1, 0) == EIO);
	assert(netutils_ifconfig_ioctl_status(-1, -1) == EIO);
}

int
main(void)
{
	test_ifconfig_ioctl_status_preserves_legacy_result();
	puts("ifconfig ioctl errno normalization regression: PASS");
	return 0;
}
