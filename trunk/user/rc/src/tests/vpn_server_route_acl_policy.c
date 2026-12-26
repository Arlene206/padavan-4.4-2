#include <assert.h>
#include <errno.h>
#include <string.h>

#include "vpn_server_route_acl_policy.h"

static void
test_route_acl_peer_lookup_bounds(void)
{
	char peer_name[VPN_SERVER_ROUTE_ACL_USERNAME_MAX + 2];

	assert(vpn_server_route_acl_peer_lookup_status("alice") == 1);

	memset(peer_name, 'a', sizeof(peer_name) - 1);
	peer_name[VPN_SERVER_ROUTE_ACL_USERNAME_MAX] = '\0';
	assert(strlen(peer_name) == VPN_SERVER_ROUTE_ACL_USERNAME_MAX);
	assert(vpn_server_route_acl_peer_lookup_status(peer_name) == 1);

	peer_name[VPN_SERVER_ROUTE_ACL_USERNAME_MAX] = 'b';
	peer_name[VPN_SERVER_ROUTE_ACL_USERNAME_MAX + 1] = '\0';
	assert(strlen(peer_name) == VPN_SERVER_ROUTE_ACL_USERNAME_MAX + 1);
	assert(vpn_server_route_acl_peer_lookup_status(peer_name) == 0);
}

static void
test_route_acl_peer_lookup_rejects_empty_identity(void)
{
	errno = 0;
	assert(vpn_server_route_acl_peer_lookup_status(NULL) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_server_route_acl_peer_lookup_status("") == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_route_acl_peer_lookup_bounds();
	test_route_acl_peer_lookup_rejects_empty_identity();
	return 0;
}
