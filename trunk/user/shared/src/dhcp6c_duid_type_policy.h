#ifndef DHCP6C_DUID_TYPE_POLICY_H
#define DHCP6C_DUID_TYPE_POLICY_H

#include <errno.h>
#include <strings.h>

/* Keep the DHCPv6 client's documented DUID type switch explicit. */
static inline int
dhcp6c_duid_type_parse(const char *value, int *duid_type)
{
	if (!value || !duid_type) {
		errno = EINVAL;
		return -1;
	}
	if (strcasecmp(value, "LL") == 0) {
		*duid_type = 3;
		return 0;
	}
	if (strcasecmp(value, "LLT") == 0) {
		*duid_type = 1;
		return 0;
	}
	errno = EINVAL;
	return -1;
}

#endif
