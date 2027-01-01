#ifndef MINIUPNPD_NFTNL_LOOKUP_POLICY_H
#define MINIUPNPD_NFTNL_LOOKUP_POLICY_H

#include <string.h>

/* Identify a DNAT redirect and exclude peer SNAT or unrelated rules. */
static inline int
miniupnpd_nft_is_redirect_dnat(const char *rule_table,
                               const char *requested_table,
                               const char *rule_chain,
                               const char *redirect_chain,
                               int rule_kind,
                               int redirect_kind,
                               unsigned int nat_type,
                               unsigned int dnat_type)
{
	if (rule_table == NULL || requested_table == NULL ||
	    rule_chain == NULL || redirect_chain == NULL)
		return 0;

	return strcmp(rule_table, requested_table) == 0 &&
	       strcmp(rule_chain, redirect_chain) == 0 &&
	       rule_kind == redirect_kind &&
	       nat_type == dnat_type;
}

static inline int
miniupnpd_nft_redirect_rule_matches(const char *rule_table,
                                    const char *requested_table,
                                    const char *rule_chain,
                                    const char *redirect_chain,
                                    int rule_kind,
                                    int redirect_kind,
                                    unsigned int nat_type,
                                    unsigned int dnat_type,
                                    int rule_protocol,
                                    int requested_protocol,
                                    unsigned int rule_external_port,
                                    unsigned int requested_external_port)
{
	return miniupnpd_nft_is_redirect_dnat(
		       rule_table, requested_table, rule_chain, redirect_chain,
		       rule_kind, redirect_kind, nat_type, dnat_type) &&
	       rule_protocol == requested_protocol &&
	       rule_external_port == requested_external_port;
}

/* Match the filter half of a redirect only for the same internal endpoint. */
static inline int
miniupnpd_nft_filter_rule_matches(const char *rule_table,
                                  const char *requested_table,
                                  const char *rule_chain,
                                  const char *forward_chain,
                                  int rule_kind,
                                  int filter_kind,
                                  unsigned int rule_action,
                                  unsigned int accept_action,
                                  unsigned int rule_ingress_ifidx,
                                  unsigned int requested_ingress_ifidx,
                                  unsigned int rule_egress_ifidx,
                                  unsigned int requested_egress_ifidx,
                                  int rule_protocol,
                                  int requested_protocol,
                                  unsigned int rule_internal_address,
                                  unsigned int requested_internal_address,
                                  unsigned int rule_internal_port,
                                  unsigned int requested_internal_port)
{
	if (rule_table == NULL || requested_table == NULL ||
	    rule_chain == NULL || forward_chain == NULL)
		return 0;

	return strcmp(rule_table, requested_table) == 0 &&
	       strcmp(rule_chain, forward_chain) == 0 &&
	       rule_kind == filter_kind &&
	       rule_action == accept_action &&
	       rule_ingress_ifidx == requested_ingress_ifidx &&
	       rule_egress_ifidx == requested_egress_ifidx &&
	       rule_protocol == requested_protocol &&
	       rule_internal_address == requested_internal_address &&
	       rule_internal_port == requested_internal_port;
}

/* Match PCP peer SNAT rules by their translated external tuple. */
static inline int
miniupnpd_nft_peer_snat_rule_matches(const char *rule_table,
                                     const char *requested_table,
                                     const char *rule_chain,
                                     const char *peer_chain,
                                     int rule_kind,
                                     int nat_rule_kind,
                                     unsigned int nat_type,
                                     unsigned int snat_type,
                                     int rule_protocol,
                                     int requested_protocol,
                                     unsigned int rule_external_port,
                                     unsigned int requested_external_port)
{
	if (rule_table == NULL || requested_table == NULL ||
	    rule_chain == NULL || peer_chain == NULL)
		return 0;

	return strcmp(rule_table, requested_table) == 0 &&
	       strcmp(rule_chain, peer_chain) == 0 &&
	       rule_kind == nat_rule_kind &&
	       nat_type == snat_type &&
	       rule_protocol == requested_protocol &&
	       rule_external_port == requested_external_port;
}

#endif /* MINIUPNPD_NFTNL_LOOKUP_POLICY_H */
