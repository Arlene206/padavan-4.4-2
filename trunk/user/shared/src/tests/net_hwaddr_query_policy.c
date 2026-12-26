#include "net_hwaddr_query_policy.h"

#include <assert.h>
#include <stdio.h>

static void
assert_zero(const unsigned char mac[6])
{
	static const unsigned char zero[6] = { 0, 0, 0, 0, 0, 0 };
	assert(memcmp(mac, zero, sizeof(zero)) == 0);
}

int
main(void)
{
	unsigned char mac[6] = { 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff };
	assert(net_hwaddr_query_prepare(NULL, mac) == EINVAL);
	assert_zero(mac);
	memset(mac, 0xaa, sizeof(mac));
	assert(net_hwaddr_query_prepare("", mac) == EINVAL);
	assert_zero(mac);
	memset(mac, 0xbb, sizeof(mac));
	assert(net_hwaddr_query_prepare("eth0", mac) == 0);
	assert_zero(mac);
	assert(net_hwaddr_query_prepare("eth0", NULL) == EINVAL);
	puts("hardware-address query output initialization regression: PASS");
	return 0;
}
