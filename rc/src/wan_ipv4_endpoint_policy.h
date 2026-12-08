/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef WAN_IPV4_ENDPOINT_POLICY_H
#define WAN_IPV4_ENDPOINT_POLICY_H

#include <arpa/inet.h>
#include <netinet/in.h>

/*
 * SIT outer endpoints and nonzero next-hop gateways must be usable IPv4
 * unicast addresses. The all-zero gateway is handled separately as the
 * existing direct-route sentinel. Private and link-local unicast remain valid.
 *
 * Reject class-zero, loopback, multicast and reserved class-E address space.
 * A subnet-directed broadcast cannot be identified without the interface
 * netmask, so that remains subject to the caller's route semantics.
 */
static inline int
wan_ipv4_address_is_usable_unicast(const struct in_addr *address)
{
	unsigned long host_order;
	unsigned int first_octet;

	if (!address)
		return 0;

	host_order = (unsigned long)ntohl(address->s_addr);
	first_octet = (unsigned int)((host_order >> 24) & 0xffUL);
	return first_octet != 0U && first_octet != 127U && first_octet < 224U;
}

static inline int
wan_ipv4_literal_is_usable_unicast(const char *text)
{
	struct in_addr address;

	return text && text[0] &&
	       inet_pton(AF_INET, text, &address) == 1 &&
	       wan_ipv4_address_is_usable_unicast(&address);
}

#endif /* WAN_IPV4_ENDPOINT_POLICY_H */
