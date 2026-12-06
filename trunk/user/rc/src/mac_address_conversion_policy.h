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
mac_address_text_conversion_allowed(const char *address)
{
	if (!address || strlen(address) != 17)
		return 0;
	if (strcasecmp(address, "FF:FF:FF:FF:FF:FF") == 0 ||
	    strcmp(address, "00:00:00:00:00:00") == 0)
		return 0;
	return 1;
}

#endif
