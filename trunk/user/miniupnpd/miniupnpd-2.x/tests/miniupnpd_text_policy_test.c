#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../miniupnpd_text_policy.h"

static void
test_safe_ctype_for_network_and_file_bytes(void)
{
	assert(miniupnpd_safe_isspace(' '));
	assert(miniupnpd_safe_isspace('\t'));
	assert(miniupnpd_safe_isspace('\r'));
	assert(!miniupnpd_safe_isspace('x'));
	assert(!miniupnpd_safe_isspace((char)0xff));
}

static void
test_trim_delimited_text_with_leading_and_trailing_space(void)
{
	char line[] = "\t  description from lease \r\n";
	char *field = miniupnpd_trim_delimited_text(line, sizeof(line), 0U);

	assert(field != NULL);
	assert(strcmp(field, "description from lease") == 0);
}

static void
test_empty_field_at_last_buffer_byte_never_reads_past_end(void)
{
	char line[4] = { 'a', 'b', 'c', '\0' };
	char *field = miniupnpd_trim_delimited_text(line, sizeof(line), 3U);

	assert(field == line + 3);
	assert(field[0] == '\0');
}

static void
test_whitespace_only_and_high_bit_fields(void)
{
	char whitespace[] = { ' ', '\t', '\r', '\0' };
	char high_bit[] = { (char)0xff, 'x', '\0' };
	char *field;

	field = miniupnpd_trim_delimited_text(whitespace, sizeof(whitespace), 0U);
	assert(field == whitespace);
	assert(field[0] == '\0');

	field = miniupnpd_trim_delimited_text(high_bit, sizeof(high_bit), 0U);
	assert(field == high_bit);
	assert((unsigned char)field[0] == 0xffU);
	assert(field[1] == 'x');
}

static void
test_missing_terminator_and_invalid_offsets_are_rejected(void)
{
	char no_terminator[] = { 'a', 'b', 'c', 'd' };
	char line[] = "field";

	assert(miniupnpd_trim_delimited_text(no_terminator,
	                                    sizeof(no_terminator), 0U) == NULL);
	assert(miniupnpd_trim_delimited_text(line, sizeof(line),
	                                    sizeof(line)) == NULL);
	assert(miniupnpd_trim_delimited_text(NULL, 4U, 0U) == NULL);
}

static void
test_lease_input_line_completion(void)
{
	assert(miniupnpd_text_input_line_complete(1, EOF, 0) == 1);
	assert(miniupnpd_text_input_line_complete(0, EOF, 0) == 1);
	assert(miniupnpd_text_input_line_complete(0, '\n', 0) == 1);
	assert(miniupnpd_text_input_line_complete(0, 'x', 0) == 0);
	assert(miniupnpd_text_input_line_complete(1, EOF, 1) == 0);
	assert(miniupnpd_text_input_line_complete(0, EOF, 1) == 0);
}

int
main(void)
{
	test_safe_ctype_for_network_and_file_bytes();
	test_trim_delimited_text_with_leading_and_trailing_space();
	test_empty_field_at_last_buffer_byte_never_reads_past_end();
	test_whitespace_only_and_high_bit_fields();
	test_missing_terminator_and_invalid_offsets_are_rejected();
	test_lease_input_line_completion();
	puts("PASS: MiniUPnP bounded text trimming and ctype input policy");
	return 0;
}
