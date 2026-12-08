#include <assert.h>
#include <stddef.h>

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


static void
test_empty_input_accepts_optional_next_pointer(void)
{
	static const char empty[] = "";
	static const char whitespace[] = " \t";
	const char *next = NULL;
	const char *cursor = whitespace;

	assert(wsd_boot_info_empty_line_result(empty, NULL) == 0);
	while (*cursor && wsd_boot_info_is_space((unsigned char)*cursor))
		++cursor;
	assert(*cursor == '\0');
	assert(wsd_boot_info_empty_line_result(cursor, &next) == 0);
	assert(next == cursor);
}

int
main(void)
{
	test_all_ascii_whitespace_is_recognized();
	test_high_bit_bytes_are_not_whitespace();
	test_other_ascii_bytes_are_not_whitespace();
	test_empty_input_accepts_optional_next_pointer();
	return 0;
}
