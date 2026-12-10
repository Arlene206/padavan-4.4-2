#ifndef MANUAL_LAN_RESOLVER_POLICY_H
#define MANUAL_LAN_RESOLVER_POLICY_H

#include <errno.h>

#include <string.h>

#include "wan_ipv4_endpoint_policy.h"

/*
 * Preserve the route API's positive errno-style result when available.
 * Some callers return -1 and leave the concrete failure in errno instead.
 * Resolver publication must not replace the last-known-good file when the
 * gateway route could not be installed.
 */
static inline int
manual_lan_resolver_route_failure_errno(int route_status, int operation_errno)
{
	if (route_status > 0)
		return route_status;
	if (operation_errno > 0)
		return operation_errno;
	return EIO;
}


/*
 * A manual LAN gateway is optional, but a configured next hop must be strict
 * dotted-quad unicast. Keep the legacy empty/all-zero no-gateway sentinels;
 * reject loopback, multicast, reserved and inet_aton-only shorthand forms.
 */
static inline int
manual_lan_gateway_parse_status(const char *text, int *has_gateway)
{
	if (!text || !has_gateway)
		return EINVAL;
	*has_gateway = 0;
	if (!text[0] || strcmp(text, "0.0.0.0") == 0)
		return 0;
	if (!wan_ipv4_literal_is_usable_unicast(text))
		return EINVAL;
	*has_gateway = 1;
	return 0;
}

#endif /* MANUAL_LAN_RESOLVER_POLICY_H */
