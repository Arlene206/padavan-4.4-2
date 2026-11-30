#ifndef MANUAL_LAN_RESOLVER_POLICY_H
#define MANUAL_LAN_RESOLVER_POLICY_H

#include <errno.h>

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

#endif /* MANUAL_LAN_RESOLVER_POLICY_H */
