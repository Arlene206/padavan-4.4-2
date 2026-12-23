#include <assert.h>
#include <stdio.h>

#include "../netfilter_nft/nftnlrdr_lookup_policy.h"

enum {
	TEST_RULE_NAT = 1,
	TEST_RULE_FILTER = 2,
	TEST_NAT_DNAT = 10,
	TEST_NAT_SNAT = 11,
	TEST_VERDICT_DROP = 0,
	TEST_VERDICT_ACCEPT = 1,
	TEST_VERDICT_DROP = 0,
	TEST_VERDICT_ACCEPT = 1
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
	assert(miniupnpd_nft_is_redirect_dnat(
		"nat", "nat", "miniupnpd", "miniupnpd", TEST_RULE_NAT,
		TEST_RULE_NAT, TEST_NAT_DNAT, TEST_NAT_DNAT) == 1);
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
	assert(miniupnpd_nft_is_redirect_dnat(
		"nat", "filter", "miniupnpd", "miniupnpd", TEST_RULE_NAT,
		TEST_RULE_NAT, TEST_NAT_DNAT, TEST_NAT_DNAT) == 0);
	assert(miniupnpd_nft_is_redirect_dnat(
		"nat", "nat", "miniupnpd-pcp-peer", "miniupnpd",
		TEST_RULE_NAT, TEST_RULE_NAT, TEST_NAT_DNAT, TEST_NAT_DNAT) == 0);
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
}

static void
test_filter_rule_requires_same_forward_tuple(void)
{
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 0, 0, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 1);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 11, 10, 0, 0, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 5, 0, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_DROP, TEST_VERDICT_ACCEPT, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_DROP, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "nat", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 0, 0, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "other-chain", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 0, 0, 6, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 0, 0, 17, 6,
		0xc000020aU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 0, 0, 6, 6,
		0xc000020bU, 0xc000020aU, 8080, 8080) == 0);
	assert(miniupnpd_nft_filter_rule_matches(
		"filter", "filter", "miniupnpd", "miniupnpd",
		TEST_RULE_FILTER, TEST_RULE_FILTER, TEST_VERDICT_ACCEPT, TEST_VERDICT_ACCEPT, 10, 10, 0, 0, 6, 6,
		0xc000020aU, 0xc000020aU, 8081, 8080) == 0);
}


static int
matches_peer_snat(const char *table, const char *chain, int rule_kind,
                  unsigned int nat_type, int protocol, unsigned int port)
{
	return miniupnpd_nft_peer_snat_rule_matches(
		table, "nat", chain, "miniupnpd-pcp-peer",
		rule_kind, TEST_RULE_NAT, nat_type, TEST_NAT_SNAT,
		protocol, 6, port, 8080);
}

static void
test_peer_snat_match_requires_full_external_tuple(void)
{
	assert(matches_peer_snat("nat", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 6, 8080) == 1);
	assert(matches_peer_snat("nat", "miniupnpd", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 6, 8080) == 0);
	assert(matches_peer_snat("nat", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_DNAT, 6, 8080) == 0);
	assert(matches_peer_snat("filter", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 6, 8080) == 0);
	assert(matches_peer_snat("nat", "miniupnpd-pcp-peer", TEST_RULE_FILTER,
	                         TEST_NAT_SNAT, 6, 8080) == 0);
	assert(matches_peer_snat("nat", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 17, 8080) == 0);
	assert(matches_peer_snat("nat", "miniupnpd-pcp-peer", TEST_RULE_NAT,
	                         TEST_NAT_SNAT, 6, 8081) == 0);
	assert(miniupnpd_nft_peer_snat_rule_matches(
		NULL, "nat", "miniupnpd-pcp-peer", "miniupnpd-pcp-peer",
		TEST_RULE_NAT, TEST_RULE_NAT, TEST_NAT_SNAT, TEST_NAT_SNAT,
		6, 6, 8080, 8080) == 0);
}

int
main(void)
{
	test_only_requested_dnat_mapping_matches();
	test_peer_snat_and_wrong_chain_are_rejected();
	test_unrelated_tables_rule_types_and_tuples_are_rejected();
	test_filter_rule_requires_same_forward_tuple();
	test_peer_snat_match_requires_full_external_tuple();
	puts("MiniUPnP nft redirect and filter lookup isolation policy: PASS");
	return 0;
}
