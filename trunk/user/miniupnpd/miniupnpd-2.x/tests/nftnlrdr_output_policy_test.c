#include <assert.h>
#include <string.h>

#include "../netfilter_nft/nftnlrdr_output_policy.h"

static void
test_internal_and_remote_addresses_use_independent_buffers(void)
{
	char iaddr[16] = "unchanged";
	char rhost[16] = "unchanged";

	miniupnpd_nft_copy_output_text(iaddr, sizeof(iaddr), "192.0.2.10");
	miniupnpd_nft_copy_output_text(rhost, sizeof(rhost), "198.51.100.20");

	assert(strcmp(iaddr, "192.0.2.10") == 0);
	assert(strcmp(rhost, "198.51.100.20") == 0);
	assert(strcmp(iaddr, "192.0.2.10") == 0);
}

static void
test_outputs_are_terminated_and_invalid_lengths_are_noops(void)
{
	char small[4] = "old";
	char untouched[8] = "keep";

	miniupnpd_nft_copy_output_text(small, sizeof(small), "abcdef");
	assert(strcmp(small, "abc") == 0);

	miniupnpd_nft_copy_output_text(untouched, 0, "bad");
	assert(strcmp(untouched, "keep") == 0);
	miniupnpd_nft_copy_output_text(untouched, -1, "bad");
	assert(strcmp(untouched, "keep") == 0);
	miniupnpd_nft_copy_output_text(NULL, sizeof(untouched), "bad");
	miniupnpd_nft_copy_output_text(untouched, sizeof(untouched), NULL);
	assert(strcmp(untouched, "keep") == 0);
}

int
main(void)
{
	test_internal_and_remote_addresses_use_independent_buffers();
	test_outputs_are_terminated_and_invalid_lengths_are_noops();
	return 0;
}
