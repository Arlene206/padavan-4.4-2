#ifndef WSD_IFADDR_POLICY_H
#define WSD_IFADDR_POLICY_H

#include <ifaddrs.h>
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

#endif /* WSD_IFADDR_POLICY_H */
