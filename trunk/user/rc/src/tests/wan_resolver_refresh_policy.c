#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "wan_resolver_refresh_policy.h"

int
main(void)
{
	assert(wan_resolver_refresh_policy_action(0) ==
	       WAN_RESOLVER_REFRESH_COMPLETE);
	assert(wan_resolver_refresh_policy_action(EIO) ==
	       WAN_RESOLVER_REFRESH_KEEP_WAN);
	assert(wan_resolver_refresh_policy_action(ENOSPC) ==
	       WAN_RESOLVER_REFRESH_KEEP_WAN);
	assert(wan_resolver_refresh_policy_action(-1) ==
	       WAN_RESOLVER_REFRESH_KEEP_WAN);
	/* DNSMasq returns a wait status when the cache reload command fails. */
	assert(wan_resolver_refresh_policy_action(256) ==
	       WAN_RESOLVER_REFRESH_KEEP_WAN);

	/* Replace-current mode excludes both WAN DNS families only when the VPN
	 * provided a usable upstream; otherwise keep the legacy WAN fallback. */
	assert(!wan_resolver_refresh_policy_replaces_wan_dns(0, 1));
	assert(!wan_resolver_refresh_policy_replaces_wan_dns(1, 1));
	assert(!wan_resolver_refresh_policy_replaces_wan_dns(2, 0));
	assert(!wan_resolver_refresh_policy_replaces_wan_dns(2, -1));
	assert(wan_resolver_refresh_policy_replaces_wan_dns(2, 1));
	assert(wan_resolver_refresh_policy_replaces_wan_dns(2, 2));
	assert(!wan_resolver_refresh_policy_replaces_wan_dns(3, 1));

	/* Nameserver inputs are emitted to resolv.conf and may also seed MAN
	 * host routes. Accept canonical private/link-local unicast, but reject
	 * inet_aton shorthand, octal/hex aliases, loopback and non-unicast space. */
	assert(resolver_ipv4_nameserver_is_usable("192.0.2.53"));
	assert(resolver_ipv4_nameserver_is_usable("10.0.0.53"));
	assert(resolver_ipv4_nameserver_is_usable("169.254.1.53"));
	assert(!resolver_ipv4_nameserver_is_usable("0.0.0.0"));
	assert(!resolver_ipv4_nameserver_is_usable("127.0.0.1"));
	assert(!resolver_ipv4_nameserver_is_usable("127.1"));
	assert(!resolver_ipv4_nameserver_is_usable("0x7f000001"));
	assert(!resolver_ipv4_nameserver_is_usable("010.0.0.1"));
	assert(!resolver_ipv4_nameserver_is_usable("224.0.0.1"));
	assert(!resolver_ipv4_nameserver_is_usable("240.0.0.1"));
	assert(!resolver_ipv4_nameserver_is_usable("255.255.255.255"));
	assert(!resolver_ipv4_nameserver_is_usable("192.000.2.53"));
	assert(!resolver_ipv4_nameserver_is_usable("192.0.2.999"));
	assert(!resolver_ipv4_nameserver_is_usable(NULL));

	/* Unsafe/missing upstream input must never report a successful refresh. */
	assert(wan_resolver_refresh_policy_blocked_status(1, 0) == 0);
	assert(wan_resolver_refresh_policy_blocked_status(1, EPERM) == 0);
	assert(wan_resolver_refresh_policy_blocked_status(0, EPERM) == EPERM);
	assert(wan_resolver_refresh_policy_blocked_status(0, EACCES) == EACCES);
	assert(wan_resolver_refresh_policy_blocked_status(0, 0) == EIO);

	/* Split DNS rules can change without changing resolv.conf. */
	assert(!wan_resolver_refresh_policy_dnsmasq_reload_required(0, 0));
	assert(wan_resolver_refresh_policy_dnsmasq_reload_required(1, 0));
	assert(wan_resolver_refresh_policy_dnsmasq_reload_required(0, 1));
	assert(wan_resolver_refresh_policy_dnsmasq_reload_required(1, 1));

	/* The pending marker is shared across short-lived DHCP callback processes. */
	{
		int pending = -1;

		assert(wan_resolver_refresh_policy_dnsmasq_pending_value(
			0, 0, &pending) == 0 && pending == 0);
		assert(wan_resolver_refresh_policy_dnsmasq_pending_value(
			0, 1, &pending) == 0 && pending == 1);
		assert(wan_resolver_refresh_policy_dnsmasq_pending_value(
			EACCES, 1, &pending) == EACCES && pending == 0);
		assert(wan_resolver_refresh_policy_dnsmasq_pending_value(
			0, -1, &pending) == EINVAL && pending == 0);
		assert(wan_resolver_refresh_policy_dnsmasq_pending_value(
			0, 2, &pending) == EINVAL && pending == 0);
		assert(wan_resolver_refresh_policy_dnsmasq_pending_value(
			0, 0, NULL) == EINVAL);
	}

	puts("WAN resolver publication/reload failure preserves active WAN/PPP state: PASS");
	return 0;
}
