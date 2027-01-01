#ifndef PADAVAN_NET_HWADDR_QUERY_POLICY_H
#define PADAVAN_NET_HWADDR_QUERY_POLICY_H

#include <errno.h>
#include <string.h>

/* Clear caller-visible state before validating the interface name. */
static inline int
net_hwaddr_query_prepare(const char *ifname, unsigned char mac[6])
{
	if (mac == NULL)
		return EINVAL;
	memset(mac, 0, 6);
	if (ifname == NULL || ifname[0] == '\0')
		return EINVAL;
	return 0;
}

#endif /* PADAVAN_NET_HWADDR_QUERY_POLICY_H */
