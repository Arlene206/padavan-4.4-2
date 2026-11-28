#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "../uqmi-wds-handle-policy.h"

static void
expect_valid(const char *text, uint32_t expected)
{
	uint32_t value = 0x12345678U;

	assert(uqmi_parse_wds_packet_data_handle(text, &value) == 0);
	assert(value == expected);
}

static void
expect_invalid(const char *text)
{
	uint32_t value = 0x12345678U;

	assert(uqmi_parse_wds_packet_data_handle(text, &value) == EINVAL);
	assert(value == 0x12345678U);
}

static void
test_valid_handles_and_explicit_all_handles_sentinel(void)
{
	expect_valid("0", 0U);
	expect_valid("1", 1U);
	expect_valid("4294967295", UINT32_MAX);
	expect_valid("0xffffffff", UINT32_MAX);
	expect_valid("0377", 255U);
	expect_valid("  +42", 42U);
}

static void
test_malformed_handles_are_rejected_without_truncation(void)
{
	expect_invalid(NULL);
	expect_invalid("");
	expect_invalid("-");
	expect_invalid("-1");
	expect_invalid("-0");
	expect_invalid("4294967296");
	expect_invalid("0x100000000");
	expect_invalid("18446744073709551616");
	expect_invalid("12tail");
	expect_invalid("12 ");
	expect_invalid("08");
	expect_invalid("0x");
	expect_invalid("   ");
}

int
main(void)
{
	test_valid_handles_and_explicit_all_handles_sentinel();
	test_malformed_handles_are_rejected_without_truncation();
	assert(uqmi_parse_wds_packet_data_handle("1", NULL) == EINVAL);
	puts("uqmi strict 32-bit WDS packet-data handle parser: PASS");
	return 0;
}
