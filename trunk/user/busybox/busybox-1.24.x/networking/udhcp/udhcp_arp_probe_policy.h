/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_ARP_PROBE_POLICY_H
#define UDHCP_ARP_PROBE_POLICY_H

/*
 * arpping() is tri-state: 1 means no conflict, 0 means an address conflict,
 * and a negative value means the probe could not be completed.
 */
enum udhcp_arp_probe_decision {
	UDHCP_ARP_PROBE_ABORT = -1,
	UDHCP_ARP_PROBE_SKIP = 0,
	UDHCP_ARP_PROBE_USE = 1
};

/* Only a completed no-conflict probe may authorize an address allocation. */
static inline enum udhcp_arp_probe_decision
udhcp_arp_probe_decision_from_result(int result)
{
	if (result == 1)
		return UDHCP_ARP_PROBE_USE;
	if (result == 0)
		return UDHCP_ARP_PROBE_SKIP;
	return UDHCP_ARP_PROBE_ABORT;
}

#endif /* UDHCP_ARP_PROBE_POLICY_H */
