#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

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

static void
test_duplicate_value_excludes_comma_delimiter(void)
{
	static const char input[] = "vendor:NETGEAR,model:router";
	const char *value = strchr(input, ':') + 1;
	const char *delimiter = strchr(value, ',');
	char *copy;

	assert(delimiter != NULL);
	copy = wsd_boot_info_duplicate_value(
		value, (size_t)(delimiter - value));
	assert(copy != NULL);
	assert(strcmp(copy, "NETGEAR") == 0);
	free(copy);
}

static void
test_duplicate_value_preserves_terminal_value(void)
{
	static const char input[] = "model:ReadyNAS 314";
	const char *value = strchr(input, ':') + 1;
	char *copy = wsd_boot_info_duplicate_value(value, strlen(value));

	assert(copy != NULL);
	assert(strcmp(copy, "ReadyNAS 314") == 0);
	free(copy);
}

static void
test_duplicate_value_rejects_null(void)
{
	errno = 0;
	assert(wsd_boot_info_duplicate_value(NULL, 4) == NULL);
	assert(errno == EINVAL);
}

static void
test_boot_info_key_matching_requires_exact_length(void)
{
	assert(wsd_boot_info_key_matches("vendor:", "vendor", 6));
	assert(wsd_boot_info_key_matches("MODEL:", "model", 5));
	assert(!wsd_boot_info_key_matches("vendor:", "ven", 3));
	assert(!wsd_boot_info_key_matches("vendor:", "vendorx", 7));
	assert(!wsd_boot_info_key_matches("vendor:", "", 0));
	assert(!wsd_boot_info_key_matches("vendor", "vendor", 6));
	assert(!wsd_boot_info_key_matches(NULL, "vendor", 6));
	assert(!wsd_boot_info_key_matches("vendor:", NULL, 6));
}

static void
test_value_end_preserves_colons_until_comma(void)
{
	static const char value[] =
		"https://router.example:8443/path,model:ReadyNAS";
	const char *end = wsd_boot_info_value_end(value);

	assert(end == strchr(value, ','));
	assert((size_t)(end - value) ==
	       strlen("https://router.example:8443/path"));
	assert(strncmp(value, "https://router.example:8443/path",
	                (size_t)(end - value)) == 0);
}

static void
test_value_end_uses_nul_when_no_comma(void)
{
	static const char value[] = "https://router.example:8443/path";
	assert(wsd_boot_info_value_end(value) == value + strlen(value));
}

static void
test_value_end_rejects_null(void)
{
	errno = 0;
	assert(wsd_boot_info_value_end(NULL) == NULL);
	assert(errno == EINVAL);
}

static void
test_value_end_reports_empty_comma_value(void)
{
	static const char value[] = ",model:ReadyNAS";
	const char *end = wsd_boot_info_value_end(value);

	assert(end == value);
	assert((size_t)(end - value) == 0);
}

static void
test_boot_info_input_iteration_stops_at_end(void)
{
	assert(wsd_boot_info_has_input("vendor:NETGEAR"));
	assert(!wsd_boot_info_has_input(""));
	assert(!wsd_boot_info_has_input(NULL));
}

int
main(void)
{
	test_boot_info_input_iteration_stops_at_end();
	test_all_ascii_whitespace_is_recognized();
	test_high_bit_bytes_are_not_whitespace();
	test_other_ascii_bytes_are_not_whitespace();
	test_empty_input_accepts_optional_next_pointer();
	test_duplicate_value_excludes_comma_delimiter();
	test_duplicate_value_preserves_terminal_value();
	test_duplicate_value_rejects_null();
	test_boot_info_key_matching_requires_exact_length();
	test_value_end_reports_empty_comma_value();
	test_value_end_preserves_colons_until_comma();
	test_value_end_uses_nul_when_no_comma();
	test_value_end_rejects_null();
	return 0;
}
