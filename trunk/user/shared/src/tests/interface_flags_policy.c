#include "interface_flags_policy.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int
main(void)
{
	unsigned short raw_flags;
	short kernel_flags;

	raw_flags = 0x0041U;
	memcpy(&kernel_flags, &raw_flags, sizeof(kernel_flags));
	assert(interface_flags_policy_value(kernel_flags) == 0x0041);

	/* IFF_DYNAMIC is 1 << 15 and must not become an API error. */
	raw_flags = 0x8000U;
	memcpy(&kernel_flags, &raw_flags, sizeof(kernel_flags));
	assert(kernel_flags < 0);
	assert(interface_flags_policy_value(kernel_flags) == 0x8000);

	raw_flags = 0x8001U;
	memcpy(&kernel_flags, &raw_flags, sizeof(kernel_flags));
	assert(interface_flags_policy_value(kernel_flags) == 0x8001);

	/* Even the all-bits-set mask is data, not the -1 ioctl sentinel. */
	raw_flags = 0xffffU;
	memcpy(&kernel_flags, &raw_flags, sizeof(kernel_flags));
	assert(interface_flags_policy_value(kernel_flags) == 0xffff);

	puts("interface flags signed-short conversion regression: PASS");
	return 0;
}
