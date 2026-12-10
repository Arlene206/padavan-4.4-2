#ifndef MAC_ADDRESS_CONVERSION_POLICY_H
#define MAC_ADDRESS_CONVERSION_POLICY_H

#include <string.h>
#include <strings.h>

/*
 * mac_conv2() converts a colon-separated MAC address to its compact form.
 * A zero or broadcast address is an unset/sentinel value and must leave the
 * caller's output empty. Check the source string before it is copied: testing
 * the destination buffer before conversion only ever tests the empty string.
 */
static inline int
mac_address_text_is_hex_digit(unsigned char value)
{
	return (value >= '0' && value <= '9') ||
	       (value >= 'a' && value <= 'f') ||
	       (value >= 'A' && value <= 'F');
}

/*
 * Validate the raw 12-character form consumed by mac_conv(). Keep malformed
 * NVRAM text and sentinel values out of the colon-separated output buffer.
 */
static inline int
mac_address_compact_text_conversion_allowed(const char *address)
{
	unsigned int i;

	if (!address || strlen(address) != 12)
		return 0;
	for (i = 0; i < 12; ++i) {
		if (!mac_address_text_is_hex_digit((unsigned char)address[i]))
			return 0;
	}
	if (strcasecmp(address, "FFFFFFFFFFFF") == 0 ||
	    strcmp(address, "000000000000") == 0)
		return 0;
	return 1;
}

static inline int
mac_address_text_conversion_allowed(const char *address)
{
	unsigned int i;

	if (!address || strlen(address) != 17)
		return 0;
	for (i = 0; i < 17; ++i) {
		if (i % 3 == 2) {
			if (address[i] != ':')
				return 0;
		} else if (!mac_address_text_is_hex_digit(
				   (unsigned char)address[i])) {
			return 0;
		}
	}
	if (strcasecmp(address, "FF:FF:FF:FF:FF:FF") == 0 ||
	    strcmp(address, "00:00:00:00:00:00") == 0)
		return 0;
	return 1;
}

#endif
