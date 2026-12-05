#ifndef PADAVAN_INTERFACE_MTU_POLICY_H
#define PADAVAN_INTERFACE_MTU_POLICY_H

#include <errno.h>
#include <stddef.h>

/* A checked MTU read never leaves a stale value on an invalid request. */
static inline int
interface_mtu_query_prepare(const char *ifname, int *mtu)
{
	if (mtu == NULL)
		return EINVAL;
	*mtu = 0;
	if (ifname == NULL || ifname[0] == '\0')
		return EINVAL;
	return 0;
}

#endif /* PADAVAN_INTERFACE_MTU_POLICY_H */
