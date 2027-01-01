#ifndef PADAVAN_LAN_SUBNET_DEFAULT_POLICY_H
#define PADAVAN_LAN_SUBNET_DEFAULT_POLICY_H

#include <errno.h>

#include "wan_nvram_status_policy.h"

/*
 * The address is the completion sentinel for a default subnet pair. Write
 * the mask first so a failed address write leaves the address empty and the
 * next startup retries both values instead of accepting a mixed pair.
 */
static inline int
lan_default_subnet_publish_with(const char *address, const char *netmask,
                                rc_wan_nvram_value_set_fn set_value,
                                void *context)
{
	struct rc_wan_nvram_value values[2];

	if (!address || !address[0] || !netmask || !netmask[0] || !set_value)
		return EINVAL;

	values[0].param_name = "lan_netmask";
	values[0].value = netmask;
	values[1].param_name = "lan_ipaddr";
	values[1].value = address;

	return rc_wan_nvram_set_required_values(
		values, (unsigned int)(sizeof(values) / sizeof(values[0])),
		set_value, context);
}

#endif
