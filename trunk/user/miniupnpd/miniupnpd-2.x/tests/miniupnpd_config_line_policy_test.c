#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "../miniupnpd_config_line_policy.h"

static void
test_empty_and_all_whitespace_lines(void)
{
	char empty[] = "";
	char blank[] = " \t\r";
	char newline[] = " \t\r\n";
	char *end;

	miniupnpd_config_trim_right(empty, empty + strlen(empty));
	assert(empty[0] == '\0');

	miniupnpd_config_trim_right(blank, blank + strlen(blank));
	assert(blank[0] == '\0');

	end = strchr(newline, '\n');
	assert(end != NULL);
	*end = '\0';
	miniupnpd_config_trim_right(newline, newline + strlen(newline));
	assert(newline[0] == '\0');
}

static void
test_key_value_whitespace_and_empty_key(void)
{
	char valid[] = " \tlisten_ip  \t= \t192.0.2.1 \t";
	char malformed[] = "=value";
	char *name;
	char *equals;
	char *value;

	name = miniupnpd_config_skip_space(valid);
	equals = strchr(name, '=');
	assert(equals != NULL);
	miniupnpd_config_trim_right(name, equals);
	*equals = '\0';
	value = miniupnpd_config_skip_space(equals + 1);
	assert(strcmp(name, "listen_ip") == 0);
	assert(strcmp(value, "192.0.2.1 \t") == 0);

	name = miniupnpd_config_skip_space(malformed);
	equals = strchr(name, '=');
	assert(equals == name);
	miniupnpd_config_trim_right(name, equals);
	*equals = '\0';
	value = miniupnpd_config_skip_space(equals + 1);
	assert(name[0] == '\0');
	assert(strcmp(value, "value") == 0);
}

static void
test_high_bit_bytes_are_safe_for_ctype(void)
{
	char input[] = { (char)0xff, 'x', '\0' };
	assert(miniupnpd_config_skip_space(input) == input);
	miniupnpd_config_trim_right(input, input + strlen(input));
	assert((unsigned char)input[0] == 0xffU);
	assert(input[1] == 'x');
}


struct config_stream_cookie {
	const char *data;
	size_t length;
	size_t offset;
	int fail_after_data;
	int fail_close;
};

static ssize_t
config_stream_read(void *opaque, char *buffer, size_t size)
{
	struct config_stream_cookie *cookie = opaque;
	size_t amount = cookie->length - cookie->offset;

	if (amount > 0) {
		if (amount > size)
			amount = size;
		memcpy(buffer, cookie->data + cookie->offset, amount);
		cookie->offset += amount;
		return (ssize_t)amount;
	}
	if (cookie->fail_after_data) {
		errno = EIO;
		return -1;
	}
	return 0;
}

static int
config_stream_close(void *opaque)
{
	struct config_stream_cookie *cookie = opaque;

	return cookie->fail_close ? -1 : 0;
}

static FILE *
open_config_stream(struct config_stream_cookie *cookie)
{
	cookie_io_functions_t functions;

	memset(&functions, 0, sizeof(functions));
	functions.read = config_stream_read;
	functions.close = config_stream_close;
	return fopencookie(cookie, "r", functions);
}


static void
test_config_read_line_handles_normal_and_final_lines(void)
{
	char buffer[8];
	struct config_stream_cookie cookie = { "abc\nxyz", 7, 0, 0, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "abc") == 0);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "xyz") == 0);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 0);
	assert(miniupnpd_config_finish_stream(stream) == 0);
}

static void
test_config_read_line_accepts_exact_buffer_boundary(void)
{
	char buffer[8];
	struct config_stream_cookie cookie = { "1234567\n", 8, 0, 0, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "1234567") == 0);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 0);
	assert(miniupnpd_config_finish_stream(stream) == 0);
}

static void
test_config_read_line_rejects_and_drains_overlong_input(void)
{
	char buffer[8];
	struct config_stream_cookie cookie = { "12345678\nok\n", 12, 0, 0, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == -2);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "ok\n") == 0);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 0);
	assert(miniupnpd_config_finish_stream(stream) == 0);
}

static void
test_config_read_line_reports_io_error(void)
{
	char buffer[8];
	struct config_stream_cookie cookie = { "ok\n", 3, 0, 1, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 1);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == -1);
	assert(miniupnpd_config_finish_stream(stream) == -1);
}

static void
test_config_read_line_rejects_embedded_nul(void)
{
	char buffer[8];
	static const char data[] = {
		'k', 'e', 'y', '=', 'x', '\0', 'y', '\n', 'o', 'k', '\n'
	};
	struct config_stream_cookie cookie = { data, sizeof(data), 0, 0, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == -3);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "ok") == 0);
	assert(miniupnpd_config_read_line(stream, buffer, sizeof(buffer)) == 0);
	assert(miniupnpd_config_finish_stream(stream) == 0);
}

static void
test_config_read_line_rejects_invalid_arguments(void)
{
	char buffer[8];

	assert(miniupnpd_config_read_line(NULL, buffer, sizeof(buffer)) == -1);
	assert(miniupnpd_config_read_line(NULL, NULL, 8) == -1);
	assert(miniupnpd_config_read_line(NULL, buffer, 1) == -1);
}

static void
test_config_stream_finish_accepts_clean_eof(void)
{
	char line[32];
	struct config_stream_cookie cookie = { "key=value\n", 10, 0, 0, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(fgets(line, sizeof(line), stream) != NULL);
	assert(fgets(line, sizeof(line), stream) == NULL);
	assert(ferror(stream) == 0);
	assert(miniupnpd_config_finish_stream(stream) == 0);
}

static void
test_config_stream_finish_rejects_read_error(void)
{
	char line[32];
	struct config_stream_cookie cookie = { "key=value\n", 10, 0, 1, 0 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(fgets(line, sizeof(line), stream) != NULL);
	assert(fgets(line, sizeof(line), stream) == NULL);
	assert(ferror(stream) != 0);
	assert(miniupnpd_config_finish_stream(stream) == -1);
}

static void
test_config_stream_finish_rejects_close_error(void)
{
	struct config_stream_cookie cookie = { "", 0, 0, 0, 1 };
	FILE *stream = open_config_stream(&cookie);

	assert(stream != NULL);
	assert(miniupnpd_config_finish_stream(stream) == -1);
}

static void
test_config_stream_finish_rejects_null_stream(void)
{
	assert(miniupnpd_config_finish_stream(NULL) == -1);
}

int
main(void)
{
	test_empty_and_all_whitespace_lines();
	test_key_value_whitespace_and_empty_key();
	test_high_bit_bytes_are_safe_for_ctype();
	test_config_read_line_handles_normal_and_final_lines();
	test_config_read_line_accepts_exact_buffer_boundary();
	test_config_read_line_rejects_and_drains_overlong_input();
	test_config_read_line_reports_io_error();
	test_config_read_line_rejects_embedded_nul();
	test_config_read_line_rejects_invalid_arguments();
	test_config_stream_finish_accepts_clean_eof();
	test_config_stream_finish_rejects_read_error();
	test_config_stream_finish_rejects_close_error();
	test_config_stream_finish_rejects_null_stream();
	puts("PASS: MiniUPnP config whitespace and pointer-boundary policy");
	return 0;
}
