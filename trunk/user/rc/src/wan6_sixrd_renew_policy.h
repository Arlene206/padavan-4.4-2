/* SPDX-License-Identifier: GPL-2.0 */
#ifndef WAN6_SIXRD_RENEW_POLICY_H
#define WAN6_SIXRD_RENEW_POLICY_H

#include <errno.h>
#include <string.h>

/* Compare the complete normalized DHCP 6rd tuple, not just its relay. */
static inline int
wan6_sixrd_dhcp_option_changed(const char *new_addr6,
                               const char *new_ipv4_mask_len,
                               const char *new_relay4,
                               const char *old_addr6,
                               const char *old_ipv4_mask_len,
                               const char *old_relay4,
                               int *changed)
{
	if (!changed)
		return EINVAL;
	*changed = 0;
	if (!new_addr6 || !new_ipv4_mask_len || !new_relay4 ||
	    !old_addr6 || !old_ipv4_mask_len || !old_relay4)
		return EINVAL;

	*changed = strcmp(new_addr6, old_addr6) != 0 ||
	           strcmp(new_ipv4_mask_len, old_ipv4_mask_len) != 0 ||
	           strcmp(new_relay4, old_relay4) != 0;
	return 0;
}

#endif /* WAN6_SIXRD_RENEW_POLICY_H */
