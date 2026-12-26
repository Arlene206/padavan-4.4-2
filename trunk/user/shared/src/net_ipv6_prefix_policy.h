#ifndef NET_IPV6_PREFIX_POLICY_H
#define NET_IPV6_PREFIX_POLICY_H

/*
 * Count contiguous leading one bits in a 128-bit IPv6 netmask. Every bit in
 * each octet matters: omitting bit zero undercounts each full octet by one.
 */
static inline int
net_ipv6_prefix_length(const unsigned char *netmask)
{
	int byte, bit, prefix = 0;

	if (!netmask)
		return -1;

	for (byte = 0; byte < 16; ++byte) {
		for (bit = 7; bit >= 0; --bit) {
			if ((netmask[byte] & (1U << bit)) == 0)
				return prefix;
			++prefix;
		}
	}
	return prefix;
}

#endif /* NET_IPV6_PREFIX_POLICY_H */
