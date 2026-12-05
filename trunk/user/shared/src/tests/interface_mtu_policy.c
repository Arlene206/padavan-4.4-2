#include "interface_mtu_policy.h"

#include <assert.h>
#include <stdio.h>

int
main(void)
{
	int mtu = 9000;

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
