#include <assert.h>
#include <stdio.h>

#include "../netfilter_nft/nftnlrdr_lookup_policy.h"

enum {
	TEST_RULE_NAT = 1,
	TEST_RULE_FILTER = 2,
	TEST_NAT_DNAT = 10,
	TEST_NAT_SNAT = 11
};

static int
matches_redirect(const char *table, const char *chain, int rule_kind,
                 unsigned int nat_type, int protocol, unsigned int port)
{
	return miniupnpd_nft_redirect_rule_matches(
		table, "nat", chain, "miniupnpd", rule_kind, TEST_RULE_NAT,
		nat_type, TEST_NAT_DNAT, protocol, 6, port, 8080);
}

static void
test_only_requested_dnat_mapping_matches(void)
{
	assert(matches_redirect("nat", "miniupnpd", TEST_RULE_NAT,
	                         TEST_NAT_DNAT, 6, 8080) == 1);
}

static void
test_peer_snat_and_wrong_chain_are_rejected(void)
{
	assert(matches_redirect("nat", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 6, 8080) == 0);
	assert(matches_redirect("nat", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_DNAT, 6, 8080) == 0);
	assert(matches_redirect("nat", "miniupnpd", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 6, 8080) == 0);
}

static void
test_unrelated_tables_rule_types_and_tuples_are_rejected(void)
{
	assert(matches_redirect("filter", "miniupnpd", TEST_RULE_NAT,
	                         TEST_NAT_DNAT, 6, 8080) == 0);
	assert(matches_redirect("nat", "miniupnpd", TEST_RULE_FILTER,
	                         TEST_NAT_DNAT, 6, 8080) == 0);
	assert(matches_redirect("nat", "miniupnpd", TEST_RULE_NAT,
	                         TEST_NAT_DNAT, 17, 8080) == 0);
	assert(matches_redirect("nat", "miniupnpd", TEST_RULE_NAT,
	                         TEST_NAT_DNAT, 6, 8081) == 0);
	assert(miniupnpd_nft_redirect_rule_matches(
		NULL, "nat", "miniupnpd", "miniupnpd", TEST_RULE_NAT,
		TEST_RULE_NAT, TEST_NAT_DNAT, TEST_NAT_DNAT, 6, 6, 8080, 8080) == 0);
	assert(miniupnpd_nft_redirect_rule_matches(
		"nat", "nat", NULL, "miniupnpd", TEST_RULE_NAT,
		TEST_RULE_NAT, TEST_NAT_DNAT, TEST_NAT_DNAT, 6, 6, 8080, 8080) == 0);
}

int
main(void)
{
	test_only_requested_dnat_mapping_matches();
	test_peer_snat_and_wrong_chain_are_rejected();
	test_unrelated_tables_rule_types_and_tuples_are_rejected();
	puts("MiniUPnP nft redirect lookup isolation policy: PASS");
	return 0;
}
