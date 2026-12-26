#ifndef HTTPD_INTERFACE_TRUST_POLICY_H
#define HTTPD_INTERFACE_TRUST_POLICY_H

#include <limits.h>
#include <string.h>

/*
 * Trust only the bridge, the configured OpenVPN server tunnel, and canonical
 * pppN interfaces numbered 10 or above. Reject numeric prefixes with suffixes
 * (for example ppp10guest), which atoi() would silently accept.
 */
static inline int
httpd_interface_ifname_is_trusted(const char *ifname,
				  const char *bridge_ifname,
				  const char *vpn_ifname)
{
	const unsigned char *cursor;
	unsigned int index = 0;

	if (!ifname || !bridge_ifname)
		return 0;
	if (strcmp(ifname, bridge_ifname) == 0)
		return 1;
	if (vpn_ifname && strcmp(ifname, vpn_ifname) == 0)
		return 1;

	if (strncmp(ifname, "ppp", 3) != 0)
		return 0;
	cursor = (const unsigned char *)ifname + 3;
	if (*cursor == '\0' || *cursor == '0')
		return 0;

	while (*cursor) {
		unsigned int digit;

		if (*cursor < '0' || *cursor > '9')
			return 0;
		digit = (unsigned int)(*cursor - '0');
		if (index > (UINT_MAX - digit) / 10U)
			return 0;
		index = index * 10U + digit;
		++cursor;
	}

	return index >= 10U;
}

#endif /* HTTPD_INTERFACE_TRUST_POLICY_H */
