#ifndef PADAVAN_IFNAME_DESCRIPTOR_POLICY_H
#define PADAVAN_IFNAME_DESCRIPTOR_POLICY_H

#include <errno.h>
#include <stddef.h>

/* Clear all caller-visible descriptor metadata before validating the query. */
static inline int
ifname_descriptor_query_prepare(const char *ifname, int *ifindex, int *wan_no)
{
	if (ifindex != NULL)
		*ifindex = 0;
	if (wan_no != NULL)
		*wan_no = 0;
	if (ifname == NULL || ifindex == NULL)
		return EINVAL;
	return 0;
}

#endif /* PADAVAN_IFNAME_DESCRIPTOR_POLICY_H */
