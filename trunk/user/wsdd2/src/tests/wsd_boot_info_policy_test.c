#include <assert.h>

#include "wsd_boot_info_policy.h"

static void
test_all_ascii_whitespace_is_recognized(void)
{
	static const unsigned char whitespace[] = {
		' ', '\t', '\n', '\v', '\f', '\r'
	};
	unsigned int i;

	for (i = 0; i < sizeof(whitespace) / sizeof(whitespace[0]); ++i)
		assert(wsd_boot_info_is_space(whitespace[i]));
}

static void
test_high_bit_bytes_are_not_whitespace(void)
{
	static const unsigned char high_bytes[] = {
		0x80U, 0x85U, 0xa0U, 0xe9U, 0xffU
	};
	unsigned int i;

	for (i = 0; i < sizeof(high_bytes) / sizeof(high_bytes[0]); ++i)
		assert(!wsd_boot_info_is_space(high_bytes[i]));
}

static void
test_other_ascii_bytes_are_not_whitespace(void)
{
	assert(!wsd_boot_info_is_space('\0'));
	assert(!wsd_boot_info_is_space('A'));
	assert(!wsd_boot_info_is_space(0x1fU));
	assert(!wsd_boot_info_is_space(0x7fU));
}

int
main(void)
{
	test_all_ascii_whitespace_is_recognized();
	test_high_bit_bytes_are_not_whitespace();
	test_other_ascii_bytes_are_not_whitespace();
	return 0;
}
