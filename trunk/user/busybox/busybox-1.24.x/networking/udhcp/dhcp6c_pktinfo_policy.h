#ifndef DHCP6C_PKTINFO_POLICY_H
#define DHCP6C_PKTINFO_POLICY_H

#include <errno.h>

typedef int (*dhcp6c_pktinfo_set_option_fn)(void *context, int option,
					    int enabled);

/* Packet-info delivery is mandatory: the DHCPv6 receive path uses the
 * ancillary interface index to reject packets received on another link.
 * Try the modern socket option first, then the legacy option when available.
 */
static inline int dhcp6c_pktinfo_enable(
	dhcp6c_pktinfo_set_option_fn set_option, void *context,
	int primary_option, int compatibility_option)
{
	int saved_errno, last_errno, status;

	if (set_option == 0) {
		errno = EINVAL;
		return -1;
	}

	saved_errno = errno;
	last_errno = ENOPROTOOPT;

	if (primary_option >= 0) {
		errno = 0;
		status = set_option(context, primary_option, 1);
		if (status == 0) {
			errno = saved_errno;
			return 0;
		}
		if (errno != 0)
			last_errno = errno;
	}

	if (compatibility_option >= 0 &&
	    compatibility_option != primary_option) {
		errno = 0;
		status = set_option(context, compatibility_option, 1);
		if (status == 0) {
			errno = saved_errno;
			return 0;
		}
		if (errno != 0)
			last_errno = errno;
	}

	errno = last_errno;
	return -1;
}

#endif
