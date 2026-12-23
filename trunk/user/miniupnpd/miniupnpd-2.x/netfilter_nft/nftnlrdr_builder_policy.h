#ifndef MINIUPNPD_NFTNL_BUILDER_POLICY_H
#define MINIUPNPD_NFTNL_BUILDER_POLICY_H

#include <errno.h>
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


/*
 * Rule builders can reject an input by returning NULL and setting errno.
 * Preserve that reason at the common netlink submission boundary, while
 * retaining EINVAL as a defensive fallback for an unset errno.
 */
static inline int
miniupnpd_nft_null_rule_errno(int builder_errno)
{
	return builder_errno != 0 ? builder_errno : EINVAL;
}

#endif /* MINIUPNPD_NFTNL_BUILDER_POLICY_H */
