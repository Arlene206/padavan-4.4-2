#ifndef MINIUPNPD_PEER_RULE_POLICY_H
#define MINIUPNPD_PEER_RULE_POLICY_H

#include <stddef.h>
#include <stdint.h>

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

#endif
