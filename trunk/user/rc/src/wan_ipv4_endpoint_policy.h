/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef WAN_IPV4_ENDPOINT_POLICY_H
#define WAN_IPV4_ENDPOINT_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <string.h>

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

/*
 * Previous firmware persisted some IPv4 values using inet_aton() spellings.
 * Reuse that parser only when removing/restoring old state. The resulting
 * address must still be usable unicast; new configuration stays canonical.
 */
static inline int
wan_ipv4_legacy_literal_is_usable_unicast(const char *text)
{
	struct in_addr address;

	return text && text[0] &&
	       inet_aton(text, &address) != 0 &&
	       wan_ipv4_address_is_usable_unicast(&address);
}

/* Empty and the exact all-zero sentinel denote no separate gateway route. */
static inline int
wan_ipv4_legacy_gateway_snapshot_cleanup_status(const char *text)
{
	if (!text)
		return EINVAL;
	if (!text[0] || strcmp(text, "0.0.0.0") == 0)
		return 0;
	return wan_ipv4_legacy_literal_is_usable_unicast(text) ? 0 : EINVAL;
}


/*
 * WAN route snapshots may contain an empty gateway or the all-zero direct
 * route sentinel. Every other configured next hop must be a canonical usable
 * unicast literal: route_add()/route_del() ultimately accept inet_aton()
 * aliases, which could otherwise target a different address than displayed.
 */
static inline int
wan_ipv4_gateway_snapshot_status(const char *text)
{
	if (!text)
		return EINVAL;
	if (!text[0] || strcmp(text, "0.0.0.0") == 0)
		return 0;
	return wan_ipv4_literal_is_usable_unicast(text) ? 0 : EINVAL;
}

/*
 * Decide whether a separate route via a unicast WAN gateway is required.
 * Empty and exact 0.0.0.0 values are valid absence/direct-route sentinels:
 * classless RFC3442 routes are installed and tracked by their route owner.
 */
static inline int
wan_ipv4_gateway_route_required_status(const char *text, int *required)
{
	int status;

	if (!required)
		return EINVAL;
	*required = 0;
	status = wan_ipv4_gateway_snapshot_status(text);
	if (status != 0)
		return status;
	*required = text[0] != '\0' && strcmp(text, "0.0.0.0") != 0;
	return 0;
}

#endif /* WAN_IPV4_ENDPOINT_POLICY_H */
