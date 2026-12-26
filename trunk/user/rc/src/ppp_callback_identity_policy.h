#ifndef PADAVAN_PPP_CALLBACK_IDENTITY_POLICY_H
#define PADAVAN_PPP_CALLBACK_IDENTITY_POLICY_H

#include <limits.h>
#include <stddef.h>
#include <string.h>

/*
 * Parse exact <prefix><decimal-unit> callback identities. The caller supplies
 * an exclusive upper bound because accepted PPP units and logical WAN units
 * have different ranges. INT_MAX + 1 represents the complete nonnegative int
 * range without overflowing the parsed result. Reject malformed/overflowed IDs.
 */
static int
ppp_callback_parse_index(const char *value, const char *prefix,
                         unsigned int max_index_exclusive, int *index_out)
{
	const unsigned char *p;
	size_t prefix_len;
	unsigned int parsed, digit, max_value;

	if (index_out)
		*index_out = -1;
	if (!value || !prefix || !index_out || max_index_exclusive == 0 ||
	    max_index_exclusive - 1U > (unsigned int)INT_MAX)
		return -1;

	prefix_len = strlen(prefix);
	if (prefix_len == 0 || strncmp(value, prefix, prefix_len) != 0)
		return -1;

	p = (const unsigned char *)value + prefix_len;
	if (*p < '0' || *p > '9')
		return -1;
	if (*p == '0' && p[1] != '\0')
		return -1;

	max_value = max_index_exclusive - 1;
	parsed = 0;
	for (; *p; ++p) {
		if (*p < '0' || *p > '9')
			return -1;

		digit = (unsigned int)(*p - '0');
		if (digit > max_value || parsed > (max_value - digit) / 10U)
			return -1;
		parsed = parsed * 10U + digit;
	}

	*index_out = (int)parsed;
	return 0;
}


/*
 * PPPoE-MWAN LINKNAME identifies a per-pppd link (wan0..wan254), not a
 * separate NVRAM WAN configuration. The RC WAN path currently owns logical
 * unit 0, so validate the complete link namespace and map each valid link
 * back to that single logical WAN unit.
 */
static inline int
ppp_callback_parse_wan_link_unit(const char *value,
                                 unsigned int max_link_count,
                                 int *logical_unit_out)
{
	int link_index;

	if (logical_unit_out)
		*logical_unit_out = -1;
	if (!logical_unit_out ||
	    ppp_callback_parse_index(value, "wan", max_link_count,
				     &link_index) != 0)
		return -1;

	*logical_unit_out = link_index >= 0 ? 0 : -1;
	return 0;
}

#endif /* PADAVAN_PPP_CALLBACK_IDENTITY_POLICY_H */
