/* SPDX-License-Identifier: GPL-2.0 */
#ifndef MINIUPNPD_IPT_TCP_MATCH_POLICY_H
#define MINIUPNPD_IPT_TCP_MATCH_POLICY_H

/* A port mapping that constrains TCP flags is not an unrestricted TCP match. */
static inline int
miniupnpd_tcp_match_has_flag_constraints(unsigned char flags_mask,
                                         unsigned char flags_compare,
                                         unsigned char inverse_flags)
{
	return flags_mask != 0 || flags_compare != 0 || inverse_flags != 0;
}

#endif /* MINIUPNPD_IPT_TCP_MATCH_POLICY_H */
