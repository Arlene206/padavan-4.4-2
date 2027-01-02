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


/*
 * IPv6 forwarding is a router function, not a prerequisite for enabling the
 * IPv6 host stack. AP mode (and the AP-safe fallback for an unreadable mode)
 * must retain router advertisements without enabling L3 forwarding.
 */
static inline int
ipv6_boot_policy_forwarding_enabled_status(int ipv6_enabled, int is_ap_mode,
                                           int *forwarding_enabled)
{
	if (!forwarding_enabled)
		return EINVAL;
	*forwarding_enabled = 0;
	if ((ipv6_enabled != 0 && ipv6_enabled != 1) ||
	    (is_ap_mode != 0 && is_ap_mode != 1))
		return EINVAL;

	*forwarding_enabled = ipv6_enabled && !is_ap_mode;
	return 0;
}

/*
 * When forwarding is not authorized (AP mode, an unreadable-mode fallback,
 * or IPv6 disabled), an IPv6 initialization error leaves global forwarding
 * state unverified. Do not let a successful IPv6 filter mask that failure.
 */
static inline int
ipv6_boot_policy_forwarding_initialization_failure_status(
	int forwarding_enabled, int ipv6_init_status)
{
	if (forwarding_enabled != 0 && forwarding_enabled != 1)
		return EINVAL;
	return forwarding_enabled ? 0 : ipv6_init_status;
}

/*
 * AP mode bypasses the router firewall/WAN gate. Any non-router mode,
 * including the AP-safe fallback after an unreadable selector, must prove
 * global IPv6 forwarding is disabled before the LAN bridge is created.
 */
static inline int
ipv6_boot_policy_ap_mode_requires_forwarding_containment(int is_ap_mode)
{
	return is_ap_mode != 0;
}

#endif /* RC_IPV6_BOOT_POLICY_H */
