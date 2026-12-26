/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_ARP_CONFLICT_POLICY_H
#define UDHCP_ARP_CONFLICT_POLICY_H

#include <stdint.h>

/*
 * An ARP reply from the probing client's own Ethernet address is not a
 * conflict. Bridges and access points may echo the client's probe back.
 * With no safe MAC, preserve the legacy fail-closed behavior.
 */
static inline int
udhcp_arp_reply_is_conflict(const uint8_t *safe_mac,
			    const uint8_t *reply_mac)
{
	unsigned int i;

	if (!safe_mac || !reply_mac)
		return 1;

	for (i = 0; i < 6U; ++i) {
		if (safe_mac[i] != reply_mac[i])
			return 1;
	}

	return 0;
}

#endif /* UDHCP_ARP_CONFLICT_POLICY_H */
