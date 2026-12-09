#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "../miniupnpd_ssdp_header_policy.h"

static void
test_bounded_decimal_fields(void)
{
	int value = -7;
	const char digits[] = { '1', '2', 'x', '\r', '\n' };

	assert(miniupnpd_ssdp_parse_decimal_field("5", 1, &value) == 0);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_decimal_field(" 5 \t", 4, &value) == 0);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_decimal_field(digits, 2, &value) == 0);
	assert(value == 12);
	assert(miniupnpd_ssdp_parse_decimal_field("0", 1, &value) == 0);
	assert(value == 0);
}

static void
test_invalid_and_overflowing_decimal_fields(void)
{
	int value = 123;

	assert(miniupnpd_ssdp_parse_decimal_field("", 0, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("  \t", 3, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("-1", 2, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("+1", 2, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("1x", 2, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("2147483648", 10, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("999999999999999999999", 21, &value) == -1);
	assert(value == 123);
	assert(miniupnpd_ssdp_parse_decimal_field("1", 1, NULL) == -1);
	assert(miniupnpd_ssdp_parse_decimal_field(NULL, 1, &value) == -1);
}

static void
test_positive_mx_policy_rejects_zero(void)
{
	int value = 17;

	assert(miniupnpd_ssdp_parse_positive_decimal_field("1", 1, &value) == 0);
	assert(value == 1);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("5", 1, &value) == 0);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("0", 1, &value) == -1);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("", 0, &value) == -1);
	assert(value == 5);
	assert(miniupnpd_ssdp_parse_positive_decimal_field("2147483648", 10,
	                                                   &value) == -1);
	assert(value == 5);
}

static void
test_mx_value_policy(void)
{
	assert(miniupnpd_ssdp_normalize_mx_value(-1, 1) == -1);
	assert(miniupnpd_ssdp_normalize_mx_value(0, 1) == -1);
	assert(miniupnpd_ssdp_normalize_mx_value(-1, 0) == 1);
	assert(miniupnpd_ssdp_normalize_mx_value(0, 0) == 1);
	assert(miniupnpd_ssdp_normalize_mx_value(1, 1) == 1);
	assert(miniupnpd_ssdp_normalize_mx_value(5, 1) == 5);
	assert(miniupnpd_ssdp_normalize_mx_value(6, 1) == 5);
	assert(miniupnpd_ssdp_normalize_mx_value(INT_MAX, 0) == 5);
}


static void
test_int_maximum_is_accepted(void)
{
	char maximum[32];
	int value = 0;

	snprintf(maximum, sizeof(maximum), "%d", INT_MAX);
	assert(miniupnpd_ssdp_parse_decimal_field(maximum, strlen(maximum),
	                                         &value) == 0);
	assert(value == INT_MAX);
}

int
main(void)
{
	test_bounded_decimal_fields();
	test_invalid_and_overflowing_decimal_fields();
	test_positive_mx_policy_rejects_zero();
	test_mx_value_policy();
	test_int_maximum_is_accepted();
	puts("PASS: MiniUPnP SSDP bounded header decimal policy");
	return 0;
}
