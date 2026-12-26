#include <assert.h>
#include <stdio.h>

#include "../netfilter_nft/nftnlrdr_expr_policy.h"

static void
test_missing_and_unsupported_names_are_rejected(void)
{
	assert(miniupnpd_nft_expr_name_is_valid(NULL) == 0);
	assert(miniupnpd_nft_expr_name_is_valid("") == 0);
	assert(miniupnpd_nft_expr_name_is_valid("log") == 0);
	assert(miniupnpd_nft_expr_name_is_valid("notrack") == 0);
	assert(miniupnpd_nft_expr_name_is_valid("unknown") == 0);
}

static void
test_supported_expression_names_are_accepted(void)
{
	assert(miniupnpd_nft_expr_name_is_valid("cmp") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("nat") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("meta") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("counter") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("payload") == 1);
	assert(miniupnpd_nft_expr_name_is_valid("immediate") == 1);
}

int
main(void)
{
	test_missing_and_unsupported_names_are_rejected();
	test_supported_expression_names_are_accepted();
	puts("MiniUPnP nft expression-name validation policy: PASS");
	return 0;
}
