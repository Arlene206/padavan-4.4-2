#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "../miniupnpd_text_policy.h"
#include "../miniupnpd_redirect_protocol_policy.h"
#include "../miniupnpd_lease_time_policy.h"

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
test_nonzero_field_offset_after_delimiter(void)
{
	char line[] = "lease: \t  description  \r\n";
	char *field = miniupnpd_trim_delimited_text(
		line, sizeof(line), 6U);

	assert(field == line + 10);
	assert(strcmp(field, "description") == 0);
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

static FILE *
open_test_stream(const void *data, size_t length)
{
	FILE *stream = tmpfile();

	assert(stream != NULL);
	assert(fwrite(data, 1, length, stream) == length);
	rewind(stream);
	return stream;
}

static void
test_bounded_lease_line_reader(void)
{
	const char valid_and_final[] = "first\nlast";
	const char overlong_and_valid[] = "123456789\nok\n";
	const char nul_and_valid[] = { 'x', '\0', 'y', '\n', 'o', 'k', '\n' };
	char buffer[16];
	char small[5];
	size_t length = 99;
	FILE *stream;
	int status;

	stream = open_test_stream(valid_and_final, sizeof(valid_and_final) - 1);
	status = miniupnpd_text_read_bounded_line(stream, buffer, sizeof(buffer), &length);
	assert(status == MINIUPNPD_TEXT_LINE_OK);
	assert(length == 5 && strcmp(buffer, "first") == 0);
	status = miniupnpd_text_read_bounded_line(stream, buffer, sizeof(buffer), &length);
	assert(status == MINIUPNPD_TEXT_LINE_OK);
	assert(length == 4 && strcmp(buffer, "last") == 0);
	assert(miniupnpd_text_read_bounded_line(
		stream, buffer, sizeof(buffer), &length) == MINIUPNPD_TEXT_LINE_EOF);
	assert(fclose(stream) == 0);

	stream = open_test_stream(overlong_and_valid, sizeof(overlong_and_valid) - 1);
	status = miniupnpd_text_read_bounded_line(stream, small, sizeof(small), &length);
	assert(status == MINIUPNPD_TEXT_LINE_INVALID);
	assert(length == 0 && small[0] == '\0');
	status = miniupnpd_text_read_bounded_line(stream, small, sizeof(small), &length);
	assert(status == MINIUPNPD_TEXT_LINE_OK);
	assert(length == 2 && strcmp(small, "ok") == 0);
	assert(fclose(stream) == 0);

	stream = open_test_stream(nul_and_valid, sizeof(nul_and_valid));
	status = miniupnpd_text_read_bounded_line(stream, buffer, sizeof(buffer), &length);
	assert(status == MINIUPNPD_TEXT_LINE_INVALID);
	assert(length == 0 && buffer[0] == '\0');
	status = miniupnpd_text_read_bounded_line(stream, buffer, sizeof(buffer), &length);
	assert(status == MINIUPNPD_TEXT_LINE_OK);
	assert(length == 2 && strcmp(buffer, "ok") == 0);
	assert(fclose(stream) == 0);

	assert(miniupnpd_text_read_bounded_line(
		NULL, buffer, sizeof(buffer), &length) == MINIUPNPD_TEXT_LINE_ERROR);
	assert(miniupnpd_text_read_bounded_line(
		NULL, buffer, 1, &length) == MINIUPNPD_TEXT_LINE_ERROR);
}

static void
test_lease_time_to_uint_policy(void)
{
	unsigned int seconds = 77U;

	assert(miniupnpd_lease_time_to_uint((time_t)0, &seconds) == 0);
	assert(seconds == 0U);
	assert(miniupnpd_lease_time_to_uint((time_t)1, &seconds) == 0);
	assert(seconds == 1U);

	errno = 0;
	assert(miniupnpd_lease_time_to_uint((time_t)-1, &seconds) == -1);
	assert(errno == EIO);
	errno = EBUSY;
	assert(miniupnpd_lease_time_to_uint((time_t)-1, &seconds) == -1);
	assert(errno == EBUSY);
	errno = 0;
	assert(miniupnpd_lease_time_to_uint((time_t)-2, &seconds) == -1);
	assert(errno == ERANGE);
	errno = 0;
	assert(miniupnpd_lease_time_to_uint((time_t)0, NULL) == -1);
	assert(errno == EINVAL);

	if (sizeof(time_t) > sizeof(unsigned int)) {
		time_t beyond_uint = (time_t)((unsigned long long)UINT_MAX + 1ULL);
		errno = 0;
		assert(miniupnpd_lease_time_to_uint(beyond_uint, &seconds) == -1);
		assert(errno == ERANGE);
	}
}

static void
test_lease_numeric_fields_are_strict_and_bounded(void)
{
	unsigned int value = 123;

	assert(miniupnpd_text_parse_positive_uint_field(
		"1", 1, 65535U, &value) == 0 && value == 1U);
	assert(miniupnpd_text_parse_positive_uint_field(
		"65535", 5, 65535U, &value) == 0 && value == 65535U);
	assert(miniupnpd_text_parse_positive_uint_field(
		"0", 1, 65535U, &value) == -1 && value == 65535U);
	assert(miniupnpd_text_parse_positive_uint_field(
		"65536", 5, 65535U, &value) == -1 && value == 65535U);
	assert(miniupnpd_text_parse_positive_uint_field(
		"-1", 2, 65535U, &value) == -1 && value == 65535U);
	assert(miniupnpd_text_parse_positive_uint_field(
		"+1", 2, 65535U, &value) == -1 && value == 65535U);
	assert(miniupnpd_text_parse_uint_field(
		"0", 1, UINT_MAX, &value) == 0 && value == 0U);
	assert(miniupnpd_text_parse_uint_field(
		"4294967295", 10, UINT_MAX, &value) == 0 && value == UINT_MAX);
	assert(miniupnpd_text_parse_uint_field(
		"4294967296", 10, UINT_MAX, &value) == -1 && value == UINT_MAX);
	assert(miniupnpd_text_parse_uint_field(
		"12x", 3, UINT_MAX, &value) == -1 && value == UINT_MAX);
	assert(miniupnpd_text_parse_uint_field(
		"", 0, UINT_MAX, &value) == -1 && value == UINT_MAX);
	assert(miniupnpd_text_parse_uint_field(
		NULL, 1, UINT_MAX, &value) == -1 && value == UINT_MAX);
}


static void
test_lease_expiry_time_policy(void)
{
	unsigned int expiry = 77U;
	time_t now = (time_t)INT_MAX;
	unsigned int available = UINT_MAX - (unsigned int)now;

	assert(miniupnpd_lease_expiry_from_time(now, 0U, &expiry) == 0);
	assert(expiry == 0U);
	assert(miniupnpd_lease_expiry_from_time(now, available, &expiry) == 0);
	assert(expiry == UINT_MAX);
	assert(miniupnpd_lease_expiry_from_time(now, available + 1U, &expiry) == -1);
	assert(errno == ERANGE && expiry == UINT_MAX);

	errno = 0;
	assert(miniupnpd_lease_expiry_from_time((time_t)-1, 1U, &expiry) == -1);
	assert(errno == EIO);
	errno = EBUSY;
	assert(miniupnpd_lease_expiry_from_time((time_t)-1, 1U, &expiry) == -1);
	assert(errno == EBUSY);
	errno = 0;
	assert(miniupnpd_lease_expiry_from_time(now, 1U, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_lease_remaining_time_policy(void)
{
	unsigned int remaining = 77U;
	time_t now = (time_t)INT_MAX;

	assert(miniupnpd_lease_remaining_from_time((time_t)-1, 0U, &remaining) == 0);
	assert(remaining == 0U);
	assert(miniupnpd_lease_remaining_from_time(
		now, (unsigned int)now + 100U, &remaining) == 0);
	assert(remaining == 100U);
	assert(miniupnpd_lease_remaining_from_time(
		now, (unsigned int)now, &remaining) == 0);
	assert(remaining == 0U);
	assert(miniupnpd_lease_remaining_from_time(
		now, (unsigned int)now - 1U, &remaining) == 0);
	assert(remaining == 0U);

	errno = 0;
	assert(miniupnpd_lease_remaining_from_time(
		(time_t)-1, 1U, &remaining) == -1);
	assert(errno == EIO);
	errno = EBUSY;
	assert(miniupnpd_lease_remaining_from_time(
		(time_t)-1, 1U, &remaining) == -1);
	assert(errno == EBUSY);
	errno = 0;
	assert(miniupnpd_lease_remaining_from_time(now, 1U, NULL) == -1);
	assert(errno == EINVAL);
}



static void
test_lease_expiry_now_permanent_and_invalid_output(void)
{
	unsigned int expiry = 123U;

	errno = EBUSY;
	assert(miniupnpd_lease_expiry_now(0U, &expiry) == 0);
	assert(expiry == 0U);
	assert(errno == EBUSY);

	errno = 0;
	assert(miniupnpd_lease_expiry_now(1U, NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_lease_remaining_now_permanent_and_invalid_output(void)
{
	unsigned int remaining = 123U;

	errno = EBUSY;
	assert(miniupnpd_lease_remaining_now(0U, &remaining) == 0);
	assert(remaining == 0U);
	assert(errno == EBUSY);

	errno = 0;
	assert(miniupnpd_lease_remaining_now(1U, NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_tomato_lease_record_parser_rejects_malformed_fields(void)
{
	char line[256];
	char protocol[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY];
	char address[32];
	char *description;
	unsigned short external_port, internal_port;
	unsigned int timestamp;
	int result;

	strcpy(line, "tcp 1234 192.168.1.4 5678 [router] 90000");
	result = miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp);
	assert(result == 0);
	assert(strcmp(protocol, "tcp") == 0);
	assert(external_port == 1234U && internal_port == 5678U);
	assert(strcmp(address, "192.168.1.4") == 0);
	assert(strcmp(description, "router") == 0);
	assert(timestamp == 90000U);

	strcpy(line, "tcp 1234 192.168.1.4 5678 [] 90000");
	result = miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp);
	assert(result == 0);
	assert(description != NULL && description[0] == '\\0');
	assert(timestamp == 90000U);

	strcpy(line, "tcp 65536 192.168.1.4 5678 [router] 90000");
	assert(miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp) != 0);

	strcpy(line, "tcp 1234 192.168.1.4 999999999999999999 [router] 90000");
	assert(miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp) != 0);

	strcpy(line, "tcp 1234 192.168.1.4 5678 [router] 4294967296");
	assert(miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp) != 0);

	strcpy(line, "tcp 1234 192.168.1.4 5678 [router 90000");
	assert(miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp) != 0);

	strcpy(line, "tcp 1234 192.168.1.4 5678 [router] 90000 trailing");
	assert(miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, sizeof(protocol), &external_port,
		address, sizeof(address), &internal_port, &description, &timestamp) != 0);

	strcpy(line, "udplite 1234 192.168.1.4 5678 [router] 90000");
	assert(miniupnpd_tomato_lease_record_parse(
		line, strlen(line), protocol, 4, &external_port, address,
		sizeof(address), &internal_port, &description, &timestamp) != 0);
}


static void
test_redirect_protocol_name_copy_is_bounded(void)
{
	char name[MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY];
	char tiny[3];

	assert(miniupnpd_redirect_protocol_copy(IPPROTO_TCP, name, sizeof(name)) == 0);
	assert(strcmp(name, "TCP") == 0);
	assert(miniupnpd_redirect_protocol_copy(IPPROTO_UDP, name, sizeof(name)) == 0);
	assert(strcmp(name, "UDP") == 0);

	errno = 0;
	assert(miniupnpd_redirect_protocol_copy(IPPROTO_TCP, tiny, sizeof(tiny)) == -1);
	assert(errno == ENOSPC);
	assert(tiny[0] == '\0');

#ifdef IPPROTO_UDPLITE
	assert(miniupnpd_redirect_protocol_copy(IPPROTO_UDPLITE, name, sizeof(name)) == 0);
	assert(strcmp(name, "UDPLITE") == 0);
	errno = 0;
	assert(miniupnpd_redirect_protocol_copy(IPPROTO_UDPLITE, tiny, sizeof(tiny)) == -1);
	assert(errno == ENOSPC);
	assert(tiny[0] == '\0');
#endif /* IPPROTO_UDPLITE */

	errno = 0;
	assert(miniupnpd_redirect_protocol_copy(IPPROTO_TCP, NULL, sizeof(name)) == -1);
	assert(errno == EINVAL);
}


static void
test_tomato_lease_description_serialization(void)
{
	char description[16];

	strcpy(description, "valid text");
	assert(miniupnpd_tomato_lease_description_is_serializable(
		description, sizeof(description)));
	description[0] = '\\0';
	assert(miniupnpd_tomato_lease_description_is_serializable(
		description, sizeof(description)));
	strcpy(description, "bad]field");
	assert(!miniupnpd_tomato_lease_description_is_serializable(
		description, sizeof(description)));
	strcpy(description, "line\\nbreak");
	assert(!miniupnpd_tomato_lease_description_is_serializable(
		description, sizeof(description)));
	strcpy(description, "line\\rbreak");
	assert(!miniupnpd_tomato_lease_description_is_serializable(
		description, sizeof(description)));
	memset(description, 'x', sizeof(description));
	assert(!miniupnpd_tomato_lease_description_is_serializable(
		description, sizeof(description)));
}

int
main(void)
{
	test_redirect_protocol_name_copy_is_bounded();
	test_safe_ctype_for_network_and_file_bytes();
	test_trim_delimited_text_with_leading_and_trailing_space();
	test_nonzero_field_offset_after_delimiter();
	test_empty_field_at_last_buffer_byte_never_reads_past_end();
	test_whitespace_only_and_high_bit_fields();
	test_missing_terminator_and_invalid_offsets_are_rejected();
	test_bounded_lease_line_reader();
	test_lease_numeric_fields_are_strict_and_bounded();
	test_lease_time_to_uint_policy();
	test_tomato_lease_record_parser_rejects_malformed_fields();
	test_tomato_lease_description_serialization();
	test_lease_expiry_now_permanent_and_invalid_output();
	test_lease_remaining_now_permanent_and_invalid_output();
	test_lease_expiry_time_policy();
	test_lease_remaining_time_policy();
	puts("PASS: MiniUPnP bounded text trimming and ctype input policy");
	return 0;
}
