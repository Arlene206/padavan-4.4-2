#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../netfilter_nft/nftnlrdr_rule_policy.h"

static void
test_length_delimited_userdata_is_owned_and_terminated(void)
{
	const char payload[] = { 'u', 'p', 'n', 'p' };
	char *copy = NULL;

	assert(miniupnpd_nft_userdata_dup(payload, sizeof(payload), &copy) == 0);
	assert(copy != NULL);
	assert(memcmp(copy, payload, sizeof(payload)) == 0);
	assert(copy[sizeof(payload)] == '\0');
	free(copy);
}

static void
test_empty_userdata_is_a_null_owned_string(void)
{
	char *copy = (char *)1;

	assert(miniupnpd_nft_userdata_dup(NULL, 0, &copy) == 0);
	assert(copy == NULL);
}

static void
test_invalid_and_overflow_inputs_fail_without_publishing(void)
{
	const char payload[] = "x";
	char *copy = (char *)1;

	errno = 0;
	assert(miniupnpd_nft_userdata_dup(NULL, 1, &copy) == -1);
	assert(errno == EINVAL);
	assert(copy == NULL);

	copy = (char *)1;
	errno = 0;
	assert(miniupnpd_nft_userdata_dup(payload, (size_t)-1, &copy) == -1);
	assert(errno == EOVERFLOW);
	assert(copy == NULL);

	errno = 0;
	assert(miniupnpd_nft_userdata_dup(payload, 1, NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_length_delimited_userdata_is_owned_and_terminated();
	test_empty_userdata_is_a_null_owned_string();
	test_invalid_and_overflow_inputs_fail_without_publishing();
	puts("MiniUPnP nftables rule userdata ownership policy: PASS");
	return 0;
}
