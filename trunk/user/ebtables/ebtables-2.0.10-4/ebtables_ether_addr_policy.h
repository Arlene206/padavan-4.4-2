#ifndef EBTABLES_ETHER_ADDR_POLICY_H
#define EBTABLES_ETHER_ADDR_POLICY_H

#include <stdio.h>
#include <stdlib.h>

/*
 * Avoid <netinet/ether.h>: it also declares struct ethhdr, conflicting with
 * the kernel UAPI copy bundled by this package in include/linux/if_ether.h.
 */
static inline int
ebtables_ether_aton(const char *text, unsigned char address[6])
{
	unsigned char parsed[6];
	const char *cursor;
	char *end;
	unsigned long value;
	int i;

	if (!text || !address)
		return -1;

	cursor = text;
	for (i = 0; i < 6; ++i) {
		value = strtoul(cursor, &end, 16);
		if (end == cursor || value > 0xff)
			return -1;
		parsed[i] = (unsigned char)value;
		if (i == 5) {
			if (*end != '\0')
				return -1;
		} else {
			if (*end != ':')
				return -1;
			cursor = end + 1;
		}
	}

	for (i = 0; i < 6; ++i)
		address[i] = parsed[i];
	return 0;
}

/* Match ether_ntoa()'s lower-case, unpadded hexadecimal representation. */
static inline const char *
ebtables_ether_ntoa(const unsigned char address[6], char text[18])
{
	if (!address || !text)
		return NULL;

	(void)snprintf(text, 18, "%x:%x:%x:%x:%x:%x",
		       (unsigned int)address[0],
		       (unsigned int)address[1],
		       (unsigned int)address[2],
		       (unsigned int)address[3],
		       (unsigned int)address[4],
		       (unsigned int)address[5]);
	return text;
}

#endif /* EBTABLES_ETHER_ADDR_POLICY_H */
