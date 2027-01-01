#ifndef WSD_IFADDR_POLICY_H
#define WSD_IFADDR_POLICY_H

#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>

/*
 * Subnet matching requires an address and a same-family netmask. getifaddrs()
 * entries without a netmask cannot safely participate in a prefix comparison
 * or the associated diagnostic inet_ntop() call.
 */
static inline int
wsd_ifaddr_has_compatible_netmask(const struct ifaddrs *ifa, int family)
{
	return ifa && ifa->ifa_addr && ifa->ifa_netmask &&
	       ifa->ifa_addr->sa_family == family &&
	       ifa->ifa_netmask->sa_family == family;
}

/*
 * Linux records the ingress interface in sin6_scope_id for link-local IPv6
 * peers. A prefix-only match is ambiguous because link-local prefixes are
 * reused on every link; require the candidate interface to match that zone.
 */
static inline int
wsd_ifaddr_matches_scope(unsigned int scope_id, const char *interface_name)
{
	if (scope_id == 0)
		return 1;
	return interface_name && if_nametoindex(interface_name) == scope_id;
}

#endif /* WSD_IFADDR_POLICY_H */
