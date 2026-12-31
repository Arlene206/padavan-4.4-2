#include <assert.h>
#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <ifaddrs.h>

#include "wsd_ifaddr_policy.h"

static void
test_ipv4_entry_requires_matching_netmask(void)
{
	struct ifaddrs entry;
	struct sockaddr_in address, netmask;

	memset(&entry, 0, sizeof(entry));
	memset(&address, 0, sizeof(address));
	memset(&netmask, 0, sizeof(netmask));
	address.sin_family = AF_INET;
	netmask.sin_family = AF_INET;
	entry.ifa_addr = (struct sockaddr *)&address;
	entry.ifa_netmask = (struct sockaddr *)&netmask;

	assert(wsd_ifaddr_has_compatible_netmask(&entry, AF_INET));
	assert(!wsd_ifaddr_has_compatible_netmask(&entry, AF_INET6));
	entry.ifa_netmask = NULL;
	assert(!wsd_ifaddr_has_compatible_netmask(&entry, AF_INET));
}

static void
test_ipv6_entry_requires_matching_netmask(void)
{
	struct ifaddrs entry;
	struct sockaddr_in6 address, netmask;

	memset(&entry, 0, sizeof(entry));
	memset(&address, 0, sizeof(address));
	memset(&netmask, 0, sizeof(netmask));
	address.sin6_family = AF_INET6;
	netmask.sin6_family = AF_INET6;
	entry.ifa_addr = (struct sockaddr *)&address;
	entry.ifa_netmask = (struct sockaddr *)&netmask;

	assert(wsd_ifaddr_has_compatible_netmask(&entry, AF_INET6));
	netmask.sin6_family = AF_INET;
	assert(!wsd_ifaddr_has_compatible_netmask(&entry, AF_INET6));
}

static void
test_missing_ifaddr_fields_are_rejected(void)
{
	struct ifaddrs entry;

	memset(&entry, 0, sizeof(entry));
	assert(!wsd_ifaddr_has_compatible_netmask(&entry, AF_INET));
	assert(!wsd_ifaddr_has_compatible_netmask(NULL, AF_INET));
}

static void
test_ipv6_scope_id_selects_matching_interface(void)
{
	unsigned int loopback_index = if_nametoindex("lo");

	assert(loopback_index != 0);
	assert(wsd_ifaddr_matches_scope(0, NULL));
	assert(wsd_ifaddr_matches_scope(loopback_index, "lo"));
	assert(!wsd_ifaddr_matches_scope(loopback_index + 1U, "lo"));
	assert(!wsd_ifaddr_matches_scope(loopback_index, NULL));
	assert(!wsd_ifaddr_matches_scope(loopback_index, "interface-that-does-not-exist"));
}

int
main(void)
{
	test_ipv6_scope_id_selects_matching_interface();
	test_ipv4_entry_requires_matching_netmask();
	test_ipv6_entry_requires_matching_netmask();
	test_missing_ifaddr_fields_are_rejected();
	return 0;
}
