#include <assert.h>
#include <stdio.h>

#include "mac_address_conversion_policy.h"

int
main(void)
{
	assert(mac_address_text_conversion_allowed("00:11:22:33:44:55"));
	assert(mac_address_text_conversion_allowed("aa:bb:cc:dd:ee:ff"));
	assert(mac_address_text_conversion_allowed("02:00:00:00:00:01"));

	assert(!mac_address_text_conversion_allowed("FF:FF:FF:FF:FF:FF"));
	assert(!mac_address_text_conversion_allowed("ff:ff:ff:ff:ff:ff"));
	assert(!mac_address_text_conversion_allowed("00:00:00:00:00:00"));
	assert(!mac_address_text_conversion_allowed(NULL));
	assert(!mac_address_text_conversion_allowed(""));
	assert(!mac_address_text_conversion_allowed("00:11:22:33:44:5"));
	assert(!mac_address_text_conversion_allowed("00-11-22-33-44-55"));
	assert(!mac_address_text_conversion_allowed("00:11:22:33:44:5g"));
	assert(!mac_address_text_conversion_allowed("00:11:22:33:44:5:"));

	puts("MAC address sentinel conversion policy regression: PASS");
	return 0;
}
