#ifndef PPP_WAN_IPUP_POLICY_H
#define PPP_WAN_IPUP_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "dhcp_lease_policy.h"

struct ppp_wan_ipup_ops {
	int (*set_interface_address)(void *context, const char *ipaddr,
				     const char *netmask);
	int (*publish_address)(void *context, const char *ipaddr,
			       const char *netmask);
	int (*clear_interface_address)(void *context);
};

/*
 * PPPD exposes peer-negotiated DNS1/DNS2 as environment strings. Treat them
 * as untrusted input: only publish complete IPv4 literals, never a truncated
 * or line-injected value into the WAN runtime DNS tuple.
 */
static inline int
ppp_wan_ipup_dns_build(char *output, size_t output_size,
		       const char *dns1, const char *dns2)
{
	const char *const values[] = { dns1, dns2 };
	size_t used = 0;
	unsigned int i;
	int invalid_input = 0;

	if (!output || output_size == 0)
		return EINVAL;
	output[0] = '\0';

	for (i = 0; i < 2U; ++i) {
		size_t length, separator;

		if (!values[i] || !values[i][0])
			continue;
		if (!dhcp_lease_ipv4_is_valid(values[i])) {
			/* Keep a valid second server when only the first is malformed. */
			invalid_input = 1;
			continue;
		}
		if (i == 1U && values[0] && values[0][0] &&
		    strcmp(values[0], values[i]) == 0)
			continue;

		length = strlen(values[i]);
		separator = used ? 1U : 0U;
		if (used > output_size ||
		    separator > output_size - used ||
		    length >= output_size - used - separator) {
			output[0] = '\0';
			return ENOSPC;
		}
		if (separator)
			output[used++] = ' ';
		memcpy(output + used, values[i], length);
		used += length;
		output[used] = '\0';
	}
	/* EINVAL reports dropped entries; valid entries remain usable. */
	return invalid_input ? EINVAL : 0;
}

/*
 * Apply PPP interface configuration before publishing its runtime NVRAM
 * tuple. Failed publication clears the new interface address and propagates
 * the original NVRAM error so WAN routes are not created from mixed state.
 */
/* IPCP local/peer addresses are installed and published as WAN endpoints.
 * Require canonical usable unicast literals; private/link-local remain valid. */
static inline int
ppp_wan_ipup_apply_address(const char *ipaddr, const char *remote_ip,
			   const char *netmask, const struct ppp_wan_ipup_ops *ops,
			   void *context)
{
	int status;

	if (!ipaddr || !*ipaddr || !wan_ipv4_literal_is_usable_unicast(ipaddr) ||
	    !remote_ip || !*remote_ip || !wan_ipv4_literal_is_usable_unicast(remote_ip) ||
	    !netmask || !*netmask || !dhcp_lease_netmask_is_valid(netmask) ||
	    !ops || !ops->set_interface_address || !ops->publish_address ||
	    !ops->clear_interface_address) {
		errno = EINVAL;
		return EINVAL;
	}

	status = ops->set_interface_address(context, ipaddr, netmask);
	if (status != 0)
		return status;

	status = ops->publish_address(context, ipaddr, netmask);
	if (status != 0) {
		/*
		 * The interface is live but its complete runtime NVRAM tuple could
		 * not be committed. Remove the address before returning to pppd.
		 */
		(void)ops->clear_interface_address(context);
		return status;
	}
	return 0;
}

/*
 * Keep the WAN route-setup error observable to the caller, but never report
 * success when releasing the callback-session lock itself failed.
 */
static inline int
ppp_wan_ipup_finish_status(int route_status, int unlock_status)
{
	if (unlock_status != 0)
		return unlock_status;
	return route_status;
}

#endif /* PPP_WAN_IPUP_POLICY_H */
