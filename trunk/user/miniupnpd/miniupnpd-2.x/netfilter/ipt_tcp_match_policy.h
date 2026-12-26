/* SPDX-License-Identifier: GPL-2.0 */
#ifndef MINIUPNPD_IPT_TCP_MATCH_POLICY_H
#define MINIUPNPD_IPT_TCP_MATCH_POLICY_H

/* Port mapping lookup must not mistake TCP option/flag filters for generic
 * TCP port matches. Only the source/destination port ranges are interpreted.
 */
static inline int
miniupnpd_tcp_match_has_non_port_constraints(unsigned char option,
                                             unsigned char flags_mask,
                                             unsigned char flags_compare,
                                             unsigned char inverse_flags)
{
	return option != 0 || flags_mask != 0 ||
	       flags_compare != 0 || inverse_flags != 0;
}

#endif /* MINIUPNPD_IPT_TCP_MATCH_POLICY_H */
