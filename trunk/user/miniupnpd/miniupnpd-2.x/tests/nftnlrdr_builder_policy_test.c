#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../netfilter_nft/nftnlrdr_builder_policy.h"

static void
test_only_ipv4_rule_families_are_supported(void)
{
	assert(miniupnpd_nft_family_is_supported(AF_INET));
	assert(!miniupnpd_nft_family_is_supported(AF_INET6));
	assert(!miniupnpd_nft_family_is_supported(0));
}

static void
test_only_tcp_and_udp_are_supported(void)
{
	assert(miniupnpd_nft_protocol_is_supported(IPPROTO_TCP));
	assert(miniupnpd_nft_protocol_is_supported(IPPROTO_UDP));
	assert(!miniupnpd_nft_protocol_is_supported(IPPROTO_ICMP));
	assert(!miniupnpd_nft_protocol_is_supported(0));
}

static void
test_interface_index_must_be_resolved(void)
{
	assert(miniupnpd_nft_ifindex_is_valid(1));
	assert(miniupnpd_nft_ifindex_is_valid(2));
	assert(!miniupnpd_nft_ifindex_is_valid(0));
}

static void
test_null_rule_preserves_builder_errno(void)
{
	assert(miniupnpd_nft_null_rule_errno(EAFNOSUPPORT) == EAFNOSUPPORT);
	assert(miniupnpd_nft_null_rule_errno(EPROTONOSUPPORT) == EPROTONOSUPPORT);
	assert(miniupnpd_nft_null_rule_errno(ENODEV) == ENODEV);
	assert(miniupnpd_nft_null_rule_errno(0) == EINVAL);
}

int
main(void)
{
	test_only_ipv4_rule_families_are_supported();
	test_only_tcp_and_udp_are_supported();
	test_interface_index_must_be_resolved();
	test_null_rule_preserves_builder_errno();
	puts("MiniUPnP nft rule builder input validation policy: PASS");
	return 0;
}
