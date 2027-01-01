#ifndef VPN_SERVER_ROUTE_ACL_POLICY_H
#define VPN_SERVER_ROUTE_ACL_POLICY_H

#include <errno.h>
#include <string.h>

/* NVRAM route-ACL usernames share the 32-byte VPN credential limit. */
#define VPN_SERVER_ROUTE_ACL_USERNAME_MAX 32

/*
 * Return 1 when the peer name can match a configured route-ACL username,
 * 0 when it is longer than any representable ACL username, and -1 for an
 * invalid empty identity. Long but otherwise valid peer names are permitted
 * by the lease format; they simply cannot have a remote-LAN ACL route.
 */
static inline int
vpn_server_route_acl_peer_lookup_status(const char *peer_name)
{
	if (!peer_name || !peer_name[0]) {
		errno = EINVAL;
		return -1;
	}
	if (strlen(peer_name) > VPN_SERVER_ROUTE_ACL_USERNAME_MAX)
		return 0;
	return 1;
}

#endif
