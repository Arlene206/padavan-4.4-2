#include <assert.h>
#include <stdio.h>

#include "../netfilter_nft/nftnlrdr_expr_policy.h"

static void
test_missing_and_empty_names_are_rejected(void)
{
	assert(miniupnpd_nft_expr_name_is_valid(NULL) == 0);
	assert(miniupnpd_nft_expr_name_is_valid("") == 0);
}

static void
test_nonempty_expression_names_are_accepted(void)
{
	assert(miniupnpd_nft_expr_name_is_valid("cmp") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("nat") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("counter") == 1);
}

int
main(void)
{
	test_missing_and_empty_names_are_rejected();
	test_nonempty_expression_names_are_accepted();
	puts("MiniUPnP nft expression-name validation policy: PASS");
	return 0;
}
