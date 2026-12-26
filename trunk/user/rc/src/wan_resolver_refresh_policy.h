#ifndef PADAVAN_WAN_RESOLVER_REFRESH_POLICY_H
#define PADAVAN_WAN_RESOLVER_REFRESH_POLICY_H

#include <errno.h>

#include "wan_ipv4_endpoint_policy.h"

/* A resolver publication or DNS reload failure must not tear down an
 * otherwise healthy WAN, PPP or VPN link. Failed publication preserves the
 * old file; a failed reload is reported after the new file is published. */
#define WAN_RESOLVER_REFRESH_COMPLETE 0
#define WAN_RESOLVER_REFRESH_KEEP_WAN 1

static inline int
wan_resolver_refresh_policy_action(int refresh_status)
{
	return (refresh_status == 0) ? WAN_RESOLVER_REFRESH_COMPLETE :
		WAN_RESOLVER_REFRESH_KEEP_WAN;
}

/* VPN replace mode must suppress every WAN-family upstream, but only
 * when the VPN supplied at least one usable DNS server. Empty/invalid VPN
 * lists retain the legacy WAN fallback instead of publishing no upstream. */
static inline int
wan_resolver_refresh_policy_replaces_wan_dns(int vpn_dns_mode,
					     int valid_vpn_dns_count)
{
	return vpn_dns_mode == 2 && valid_vpn_dns_count > 0;
}

/* Reject inet_aton() shorthand/octal/hex aliases and non-unicast
 * upstreams before they reach resolv.conf or MAN DNS host routes. Local
 * loopback would send dnsmasq's upstream queries back into itself. */
static inline int
resolver_ipv4_nameserver_is_usable(const char *value)
{
	return wan_ipv4_literal_is_usable_unicast(value);
}

/* A published resolv.conf is not a complete refresh when the DNSMasq
 * upstream snapshot is unsafe and the cache signal must be suppressed. */
static inline int
wan_resolver_refresh_policy_blocked_status(int dns_servers_ready,
					   int validation_status)
{
	if (dns_servers_ready)
		return 0;
	return validation_status != 0 ? validation_status : EIO;
}

/*
 * DNSMasq consumes split-DNS upstream rules separately from resolv.conf.
 * A changed server snapshot therefore needs a reload even when resolv.conf
 * itself is byte-for-byte unchanged.
 */
static inline int
wan_resolver_refresh_policy_dnsmasq_reload_required(int resolv_changed,
						   int dns_servers_reload_pending)
{
	return resolv_changed != 0 || dns_servers_reload_pending != 0;
}

/*
 * A reload request is stored in shared volatile NVRAM because resolver
 * refreshes may run in separate udhcpc.script processes. Treat missing keys
 * as zero at the checked-read boundary; reject malformed stored values.
 */
static inline int
wan_resolver_refresh_policy_dnsmasq_pending_value(int read_status,
						 int configured_pending,
						 int *pending)
{
	if (!pending)
		return EINVAL;
	*pending = 0;
	if (read_status != 0)
		return read_status;
	if (configured_pending != 0 && configured_pending != 1)
		return EINVAL;
	*pending = configured_pending;
	return 0;
}


#endif /* PADAVAN_WAN_RESOLVER_REFRESH_POLICY_H */
