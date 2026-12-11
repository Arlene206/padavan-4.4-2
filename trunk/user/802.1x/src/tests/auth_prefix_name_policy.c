#include <assert.h>
#include <limits.h>

#include "auth_prefix_name_policy.h"

static void
test_ascii_decimal_suffix_range(void)
{
	int value;

	for (value = 0; value <= UCHAR_MAX; value++) {
		int expected = value >= '0' && value <= '9';

		assert(auth_prefix_last_byte_is_ascii_digit(value) == expected);
	}
}

static void
test_negative_and_non_ascii_values_are_not_digits(void)
{
	assert(!auth_prefix_last_byte_is_ascii_digit(-1));
	assert(!auth_prefix_last_byte_is_ascii_digit(0x80));
	assert(!auth_prefix_last_byte_is_ascii_digit(UCHAR_MAX));
}

int
main(void)
{
	test_ascii_decimal_suffix_range();
	test_negative_and_non_ascii_values_are_not_digits();
	return 0;
}
