#ifndef MINIUPNPD_NFTNL_BUILDER_POLICY_H
#define MINIUPNPD_NFTNL_BUILDER_POLICY_H

#include <stdint.h>
#include <netinet/in.h>

static inline int
miniupnpd_nft_family_is_supported(unsigned int family)
{
	return family == AF_INET;
}

static inline int
miniupnpd_nft_protocol_is_supported(unsigned int protocol)
{
	return protocol == IPPROTO_TCP || protocol == IPPROTO_UDP;
}

static inline int
miniupnpd_nft_ifindex_is_valid(uint32_t ifindex)
{
	return ifindex != 0;
}

#endif /* MINIUPNPD_NFTNL_BUILDER_POLICY_H */
