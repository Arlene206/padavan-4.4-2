#ifndef PADAVAN_ETHER_ADDR_PARSE_POLICY_H
#define PADAVAN_ETHER_ADDR_PARSE_POLICY_H

#include <string.h>

static inline int
ether_addr_parse_hex_digit(char value)
{
	if (value >= '0' && value <= '9')
		return value - '0';
	if (value >= 'a' && value <= 'f')
		return value - 'a' + 10;
	if (value >= 'A' && value <= 'F')
		return value - 'A' + 10;
	return -1;
}

/* Parse only the canonical six-octet xx:xx:xx:xx:xx:xx form. */
static inline int
ether_addr_parse_policy(const char *text, unsigned char address[6])
{
	unsigned char parsed[6];
	int high, low;
	int i;

	if (!text || !address)
		return 0;
	/*
	 * Validate the complete canonical length before indexed reads. Without
	 * this guard a short C string can be read past its terminating NUL while
	 * inspecting a later octet.
	 */
	if (strlen(text) != 17)
		return 0;
	for (i = 0; i < 6; ++i) {
		high = ether_addr_parse_hex_digit(text[i * 3]);
		if (high < 0)
			return 0;
		low = ether_addr_parse_hex_digit(text[i * 3 + 1]);
		if (low < 0)
			return 0;
		parsed[i] = (unsigned char)((high << 4) | low);
		if (i != 5 && text[i * 3 + 2] != ':')
			return 0;
	}
	/* strlen() above already proved that byte 17 is the terminator. */
	memcpy(address, parsed, sizeof(parsed));
	return 1;
}

#endif /* PADAVAN_ETHER_ADDR_PARSE_POLICY_H */
