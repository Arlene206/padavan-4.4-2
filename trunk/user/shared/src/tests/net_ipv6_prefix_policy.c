#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "net_ipv6_prefix_policy.h"

static void
make_mask(unsigned char mask[16], int prefix)
{
	int bit;

	memset(mask, 0, 16);
	for (bit = 0; bit < prefix; ++bit)
		mask[bit / 8] |= (unsigned char)(0x80U >> (bit % 8));
}

int
main(void)
{
	unsigned char mask[16];
	int prefix;

	/* All 129 canonical prefix lengths, not only byte-aligned cases. */
	for (prefix = 0; prefix <= 128; ++prefix) {
		make_mask(mask, prefix);
		assert(net_ipv6_prefix_length(mask) == prefix);
	}

	assert(net_ipv6_prefix_length(NULL) == -1);

	/* Regressions for the old bit-zero omission. */
	make_mask(mask, 64);
	assert(net_ipv6_prefix_length(mask) == 64);
	make_mask(mask, 128);
	assert(net_ipv6_prefix_length(mask) == 128);

	puts("IPv6 prefix-length policy: PASS");
	return 0;
}
