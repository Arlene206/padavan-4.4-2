#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../ebtables_ether_addr_policy.h"

static void
test_parse_unpadded_and_padded_addresses(void)
{
	unsigned char address[6];

	assert(ebtables_ether_aton("0:1:2:a:ff:10", address) == 0);
	assert(address[0] == 0 && address[1] == 1 && address[2] == 2);
	assert(address[3] == 10 && address[4] == 255 && address[5] == 16);

	assert(ebtables_ether_aton("00:11:22:33:44:55", address) == 0);
	assert(address[0] == 0x00 && address[1] == 0x11);
	assert(address[2] == 0x22 && address[3] == 0x33);
	assert(address[4] == 0x44 && address[5] == 0x55);

	assert(ebtables_ether_aton("0x0:0x11:0x22:0x33:0x44:0x55", address) == 0);
	assert(address[0] == 0 && address[5] == 0x55);
}

static void
test_parse_rejects_malformed_addresses_without_partial_write(void)
{
	unsigned char address[6] = {1, 2, 3, 4, 5, 6};
	unsigned char expected[6] = {1, 2, 3, 4, 5, 6};

	assert(ebtables_ether_aton("00:11:22:33:44", address) == -1);
	assert(memcmp(address, expected, sizeof(address)) == 0);
	assert(ebtables_ether_aton("00:11:22:33:44:55:66", address) == -1);
	assert(ebtables_ether_aton("00:11:22:33:44:gg", address) == -1);
	assert(ebtables_ether_aton("00:11:22:33:44:100", address) == -1);
	assert(ebtables_ether_aton("", address) == -1);
	assert(ebtables_ether_aton(NULL, address) == -1);
	assert(ebtables_ether_aton("00:11:22:33:44:55", NULL) == -1);
}

static void
test_ether_ntoa_compatible_text(void)
{
	unsigned char address[6] = {0, 1, 10, 15, 16, 255};
	char text[18];

	assert(ebtables_ether_ntoa(address, text) == text);
	assert(strcmp(text, "0:1:a:f:10:ff") == 0);
	assert(ebtables_ether_ntoa(NULL, text) == NULL);
	assert(ebtables_ether_ntoa(address, NULL) == NULL);
}

int
main(void)
{
	test_parse_unpadded_and_padded_addresses();
	test_parse_rejects_malformed_addresses_without_partial_write();
	test_ether_ntoa_compatible_text();
	puts("ebtables ethernet address conversion regression: PASS");
	return 0;
}
