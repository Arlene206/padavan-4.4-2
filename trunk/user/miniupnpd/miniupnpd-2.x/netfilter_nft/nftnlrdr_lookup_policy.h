#ifndef MINIUPNPD_NFTNL_LOOKUP_POLICY_H
#define MINIUPNPD_NFTNL_LOOKUP_POLICY_H

#include <string.h>

/* Reject peer SNAT and unrelated tables during a redirect-rule lookup. */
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
	if (rule_table == NULL || requested_table == NULL ||
	    rule_chain == NULL || redirect_chain == NULL)
		return 0;

	return strcmp(rule_table, requested_table) == 0 &&
	       strcmp(rule_chain, redirect_chain) == 0 &&
	       rule_kind == redirect_kind &&
	       nat_type == dnat_type &&
	       rule_protocol == requested_protocol &&
	       rule_external_port == requested_external_port;
}

#endif /* MINIUPNPD_NFTNL_LOOKUP_POLICY_H */
