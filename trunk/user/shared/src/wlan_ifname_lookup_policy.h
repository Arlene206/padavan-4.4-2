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

/*
 * Prefer an active VIF for private radio ioctls, but retain a way to wake a
 * radio after a scheduled-off restart has left every registered VIF DOWN.
 * The presence fallback is deliberately used only when no VIF is UP.
 */
static inline const char *
wlan_ifname_find_for_radio_control(const char *const *ifnames, size_t count,
				   int (*is_up)(const char *ifname),
				   int (*is_present)(const char *ifname))
{
	size_t i;
	const char *first_present = NULL;

	if (!ifnames || !is_up || !is_present)
		return NULL;

	for (i = 0; i < count; ++i) {
		if (!ifnames[i])
			continue;
		if (is_up(ifnames[i]))
			return ifnames[i];
		if (!first_present && is_present(ifnames[i]))
			first_present = ifnames[i];
	}
	return first_present;
}

#endif
