#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "ether_addr_parse_policy.h"

static void
expect_valid(const char *text, const unsigned char expected[6])
{
	unsigned char actual[6] = { 0, 0, 0, 0, 0, 0 };
	assert(ether_addr_parse_policy(text, actual) == 1);
	assert(memcmp(actual, expected, 6) == 0);
}

static void
expect_invalid_without_mutation(const char *text)
{
	static const unsigned char original[6] = { 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff };
	unsigned char actual[6];
	memcpy(actual, original, sizeof(actual));
	assert(ether_addr_parse_policy(text, actual) == 0);
	assert(memcmp(actual, original, sizeof(actual)) == 0);
}

int
main(void)
{
	static const unsigned char lower[6] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };
	static const unsigned char upper[6] = { 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff };
	static const unsigned char mixed[6] = { 0xa0, 0xb1, 0xc2, 0xd3, 0xe4, 0xf5 };
	expect_valid("00:11:22:33:44:55", lower);
	expect_valid("AA:BB:CC:DD:EE:FF", upper);
	expect_valid("a0:B1:c2:D3:e4:F5", mixed);
	expect_invalid_without_mutation(NULL);
	expect_invalid_without_mutation("");
	expect_invalid_without_mutation("0");
	expect_invalid_without_mutation("00");
	expect_invalid_without_mutation("00:11");
	expect_invalid_without_mutation("00:11:22:33:44");
	expect_invalid_without_mutation("0:11:22:33:44:55");
	expect_invalid_without_mutation("000:11:22:33:44:55");
	expect_invalid_without_mutation("001122334455");
	expect_invalid_without_mutation("00-11-22-33-44-55");
	expect_invalid_without_mutation("00:11:22:33:44:5g");
	expect_invalid_without_mutation("gg:gg:gg:gg:gg:gg");
	expect_invalid_without_mutation("00:11:22:33:44:55:66");
	expect_invalid_without_mutation(" 00:11:22:33:44:55");
	expect_invalid_without_mutation("00:11:22:33:44:55 ");
	assert(ether_addr_parse_policy("00:11:22:33:44:55", NULL) == 0);
	puts("canonical Ethernet address parser regression: PASS");
	return 0;
}
