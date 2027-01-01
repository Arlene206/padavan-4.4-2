#include "ifname_descriptor_policy.h"

#include <assert.h>
#include <stdio.h>

int
main(void)
{
	int ifindex = 8;
	int wan_no = 3;

	assert(ifname_descriptor_query_prepare(NULL, &ifindex, &wan_no) == EINVAL);
	assert(ifindex == 0 && wan_no == 0);

	ifindex = 8;
	wan_no = 3;
	assert(ifname_descriptor_query_prepare("eth0", NULL, &wan_no) == EINVAL);
	assert(wan_no == 0);

	ifindex = 8;
	wan_no = 3;
	assert(ifname_descriptor_query_prepare("missing0", &ifindex, &wan_no) == 0);
	assert(ifindex == 0 && wan_no == 0);

	ifindex = 8;
	assert(ifname_descriptor_query_prepare("eth0", &ifindex, NULL) == 0);
	assert(ifindex == 0);

	puts("interface descriptor output initialization regression: PASS");
	return 0;
}
