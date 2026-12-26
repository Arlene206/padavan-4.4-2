/* SPDX-License-Identifier: GPL-2.0 */
#ifndef PADAVAN_WAN6_DHCP_FLAGS_POLICY_H
#define PADAVAN_WAN6_DHCP_FLAGS_POLICY_H

#include <errno.h>

#define WAN6_DHCP_BOOLEAN_FLAG_MAX 3U

/*
 * DHCPv6 WAN address, DNS and delegated-prefix switches are boolean NVRAM
 * selectors. A syntactically valid integer such as -1 or 2 must not silently
 * become "enabled" merely because its value is nonzero. Clear the whole
 * snapshot on a domain error so no caller can consume a partial tuple.
 */
static inline int
wan6_dhcp_flags_validate(int *flags, unsigned int count)
{
	unsigned int i;

	if (!flags || count == 0 || count > WAN6_DHCP_BOOLEAN_FLAG_MAX)
		return EINVAL;

	for (i = 0; i < count; ++i) {
		if (flags[i] != 0 && flags[i] != 1) {
			unsigned int j;

			for (j = 0; j < count; ++j)
				flags[j] = 0;
			return EINVAL;
		}
	}

	return 0;
}

#endif /* PADAVAN_WAN6_DHCP_FLAGS_POLICY_H */
