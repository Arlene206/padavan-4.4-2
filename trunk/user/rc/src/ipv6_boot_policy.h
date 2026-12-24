#ifndef RC_IPV6_BOOT_POLICY_H
#define RC_IPV6_BOOT_POLICY_H

#include <errno.h>

/*
 * Resolve the IPv6 state from one already-checked service-type snapshot.
 * A read failure must leave IPv6 disabled/unknown rather than silently
 * treating the service as enabled; callers can then keep WAN startup gated.
 */
static inline int
ipv6_boot_policy_enabled_status(int read_status, int ipv6_type,
                                int disabled_type, int *ipv6_enabled)
{
	if (!ipv6_enabled)
		return EINVAL;
	*ipv6_enabled = 0;
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;

	*ipv6_enabled = (ipv6_type != disabled_type);
	return 0;
}

#endif /* RC_IPV6_BOOT_POLICY_H */
