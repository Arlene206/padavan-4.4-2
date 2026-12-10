#include "interface_mtu_policy.h"

#include <assert.h>
#include <stdio.h>

static void
test_legacy_mtu_ioctl_failure_is_visible_without_changing_fallback(void)
{
	assert(interface_mtu_legacy_ioctl_status(0, EACCES) == 0);
	assert(interface_mtu_legacy_ioctl_status(1, ENODEV) == 0);
	assert(interface_mtu_legacy_ioctl_status(-1, EACCES) == EACCES);
	assert(interface_mtu_legacy_ioctl_status(-1, 0) == EIO);
	assert(interface_mtu_legacy_ioctl_status(-1, -1) == EIO);
}


int
main(void)
{
	int mtu = 9000;

	test_legacy_mtu_ioctl_failure_is_visible_without_changing_fallback();

	assert(interface_mtu_query_prepare(NULL, &mtu) == EINVAL);
	assert(mtu == 0);
	mtu = 9000;
	assert(interface_mtu_query_prepare("", &mtu) == EINVAL);
	assert(mtu == 0);
	mtu = 9000;
	assert(interface_mtu_query_prepare("eth0", &mtu) == 0);
	assert(mtu == 0);
	assert(interface_mtu_query_prepare("eth0", NULL) == EINVAL);
	puts("interface MTU status output initialization regression: PASS");
	return 0;
}
