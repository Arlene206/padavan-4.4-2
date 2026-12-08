/*
 * Select the first active wireless interface from a band-priority list.
 * Keep this policy independent of router headers so it can be host-tested.
 */
#ifndef WLAN_IFNAME_LOOKUP_POLICY_H
#define WLAN_IFNAME_LOOKUP_POLICY_H

#include <stddef.h>

static inline const char *
wlan_ifname_find_first_up(const char *const *ifnames, size_t count,
			  int (*is_up)(const char *ifname))
{
	size_t i;

	if (!ifnames || !is_up)
		return NULL;

	for (i = 0; i < count; ++i) {
		if (ifnames[i] && is_up(ifnames[i]))
			return ifnames[i];
	}
	return NULL;
}

#endif
