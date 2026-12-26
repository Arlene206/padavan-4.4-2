#ifndef MINIUPNPD_PEER_RULE_POLICY_H
#define MINIUPNPD_PEER_RULE_POLICY_H

#include <stddef.h>
#include <stdint.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/* Addresses are network byte order; ports are host byte order. */
struct miniupnpd_peer_rule_key {
	uint32_t eaddr;
	uint32_t iaddr;
	uint32_t rhost;
	uint16_t eport;
	uint16_t iport;
	uint16_t rport;
	uint8_t proto;
};

/*
 * Firewall PEER rules are exact IPv4 tuples. Reject unspecified, loopback,
 * multicast, broadcast and reserved addresses, while retaining private and
 * link-local unicast endpoints used by local/routed peers.
 */
static inline int
miniupnpd_peer_rule_ipv4_address_is_usable(uint32_t address)
{
	uint32_t host_address = ntohl(address);

	if ((host_address & 0xff000000U) == 0x00000000U ||
	    (host_address & 0xff000000U) == 0x7f000000U ||
	    IN_MULTICAST(host_address) ||
	    host_address == INADDR_BROADCAST ||
	    (host_address & 0xf0000000U) == 0xf0000000U)
		return 0;
	return 1;
}

/*
 * This is the final backend boundary: no caller may publish a broad or
 * wildcard PEER rule, even if it bypasses PCP request validation.
 */
static inline int
miniupnpd_peer_rule_key_is_usable(
	const struct miniupnpd_peer_rule_key *key)
{
	return key != NULL &&
	       (key->proto == IPPROTO_TCP || key->proto == IPPROTO_UDP) &&
	       key->eport != 0 && key->iport != 0 && key->rport != 0 &&
	       miniupnpd_peer_rule_ipv4_address_is_usable(key->eaddr) &&
	       miniupnpd_peer_rule_ipv4_address_is_usable(key->iaddr) &&
	       miniupnpd_peer_rule_ipv4_address_is_usable(key->rhost);
}

static inline int
miniupnpd_peer_rule_key_equal(
	const struct miniupnpd_peer_rule_key *left,
	const struct miniupnpd_peer_rule_key *right)
{
	return left != NULL && right != NULL &&
	       left->eaddr == right->eaddr &&
	       left->iaddr == right->iaddr &&
	       left->rhost == right->rhost &&
	       left->eport == right->eport &&
	       left->iport == right->iport &&
	       left->rport == right->rport &&
	       left->proto == right->proto;
}


/*
 * A PCP PEER enumeration candidate must be the exact, single-tuple SNAT rule
 * emitted by addpeernatrule(). Do not expose unrelated postrouting rules such
 * as port-triggering MASQUERADE entries as PCP PEER mappings.
 */
static inline int
miniupnpd_peer_rule_is_exact_snat(
	int protocol, int is_snat_target, int match_protocol, int single_range,
	uint32_t external_addr_min, uint32_t external_addr_max,
	uint16_t external_port_min, uint16_t external_port_max,
	uint16_t internal_port_min, uint16_t internal_port_max,
	uint16_t remote_port_min, uint16_t remote_port_max,
	int has_non_port_constraints)
{
	if (!is_snat_target || !single_range || has_non_port_constraints)
		return 0;
	if (protocol != match_protocol ||
	    (protocol != IPPROTO_TCP && protocol != IPPROTO_UDP))
		return 0;
	return external_addr_min == external_addr_max &&
	       external_port_min == external_port_max &&
	       internal_port_min == internal_port_max &&
	       remote_port_min == remote_port_max;
}

#endif
