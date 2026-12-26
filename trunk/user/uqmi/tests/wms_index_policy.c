#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "../uqmi-wms-index-policy.h"

static void
expect_valid(const char *text, uint32_t expected)
{
	uint32_t value = 0x12345678U;

	assert(uqmi_parse_wms_message_index(text, &value) == 0);
	assert(value == expected);
}

static void
expect_invalid(const char *text)
{
	uint32_t value = 0x12345678U;

	assert(uqmi_parse_wms_message_index(text, &value) == EINVAL);
	assert(value == 0x12345678U);
}

static void
test_valid_decimal_message_indexes(void)
{
	expect_valid("0", 0U);
	expect_valid("1", 1U);
	expect_valid("4294967295", UINT32_MAX);
	expect_valid("0008", 8U);
	expect_valid("  +42", 42U);
}

static void
test_malformed_message_indexes_are_rejected(void)
{
	expect_invalid(NULL);
	expect_invalid("");
	expect_invalid("-");
	expect_invalid("-1");
	expect_invalid("-0");
	expect_invalid("4294967296");
	expect_invalid("18446744073709551616");
	expect_invalid("12tail");
	expect_invalid("12 ");
	expect_invalid("0x10");
	expect_invalid("   ");
}

int
main(void)
{
	test_valid_decimal_message_indexes();
	test_malformed_message_indexes_are_rejected();
	assert(uqmi_parse_wms_message_index("1", NULL) == EINVAL);
	puts("uqmi strict 32-bit WMS message-index parser: PASS");
	return 0;
}
