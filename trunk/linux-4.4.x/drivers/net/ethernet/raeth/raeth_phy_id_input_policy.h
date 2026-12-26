#ifndef RAETH_PHY_ID_INPUT_POLICY_H
#define RAETH_PHY_ID_INPUT_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#include <linux/string.h>
#else
#include <errno.h>
#include <string.h>
#endif

#include "mii_mgr_phy_address_policy.h"

/*
 * Parse the optional "<ifname> <phy-id>" procfs form or a bare decimal PHY
 * address. Keep the selected device tied to the caller's fixed interface,
 * validate the five-bit Clause 22/45 address, and accept shell LF/CRLF endings.
 */
static inline int
raeth_phy_id_input_parse(const char *input, unsigned int length,
			 const char *expected_ifname, unsigned int *phy_id)
{
	unsigned int end = length;
	unsigned int position = 0;
	unsigned int digits = 0;
	unsigned int parsed = 0;
	unsigned int ifname_length = 0;

	if (!input || !expected_ifname || !expected_ifname[0] || !phy_id ||
	    length == 0)
		return -EINVAL;

	if (input[end - 1] == '\n') {
		--end;
		if (end > 0 && input[end - 1] == '\r')
			--end;
	}
	if (end == 0)
		return -EINVAL;

	if ((input[0] >= 'A' && input[0] <= 'Z') ||
	    (input[0] >= 'a' && input[0] <= 'z')) {
		while (expected_ifname[ifname_length])
			++ifname_length;
		if (end <= ifname_length ||
		    memcmp(input, expected_ifname, ifname_length) != 0)
			return -EINVAL;
		position = ifname_length;
		if (input[position] != ' ' && input[position] != '\t')
			return -EINVAL;
		while (position < end &&
		       (input[position] == ' ' || input[position] == '\t'))
			++position;
	}

	for (; position < end; ++position) {
		unsigned char ch = (unsigned char)input[position];

		if (ch < '0' || ch > '9' || digits >= 2)
			return -EINVAL;
		parsed = parsed * 10U + (unsigned int)(ch - '0');
		++digits;
	}
	if (digits == 0 || mii_mgr_phy_address_status(parsed) != 0)
		return -EINVAL;

	*phy_id = parsed;
	return 0;
}

#endif /* RAETH_PHY_ID_INPUT_POLICY_H */
