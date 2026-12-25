#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "xl2tpd_config_line_policy.h"

static FILE *
stream_from_bytes(const void *data, size_t length)
{
	FILE *stream = tmpfile();

	assert(stream != NULL);
	assert(fwrite(data, 1, length, stream) == length);
	rewind(stream);
	return stream;
}

static void
test_normal_lines_and_final_line_without_newline(void)
{
	static const char contents[] = "alpha=beta\nlast=line";
	char buffer[16];
	FILE *stream = stream_from_bytes(contents, sizeof(contents) - 1U);

	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "alpha=beta") == 0);
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "last=line") == 0);
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 0);
	fclose(stream);
}

static void
test_largest_line_that_fits_is_accepted(void)
{
	static const char contents[] = "1234567\n";
	char buffer[8];
	FILE *stream = stream_from_bytes(contents, sizeof(contents) - 1U);

	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "1234567") == 0);
	fclose(stream);
}

static void
test_embedded_nul_at_start_is_rejected_and_drained(void)
{
	static const unsigned char contents[] = { 0, 'x', '\n', 'o', 'k', '\n' };
	char buffer[8];
	FILE *stream = stream_from_bytes(contents, sizeof(contents));

	errno = 0;
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == -1);
	assert(errno == EILSEQ);
	assert(buffer[1] == '\0');
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "ok") == 0);
	fclose(stream);
}

static void
test_embedded_nul_after_text_is_rejected(void)
{
	static const unsigned char contents[] = { 'a', 'b', 0, 'c', '\n' };
	char buffer[8];
	FILE *stream = stream_from_bytes(contents, sizeof(contents));

	errno = 0;
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == -1);
	assert(errno == EILSEQ);
	fclose(stream);
}

static void
test_overlong_line_is_rejected_and_drained(void)
{
	char contents[32];
	char buffer[8];
	FILE *stream;

	memset(contents, 'x', 20);
	contents[20] = '\n';
	memcpy(contents + 21, "ok\n", 3);
	stream = stream_from_bytes(contents, 24);

	errno = 0;
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == -1);
	assert(errno == EOVERFLOW);
	assert(buffer[sizeof(buffer) - 1U] == '\0');
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "ok") == 0);
	fclose(stream);
}

static void
test_long_trailing_comment_is_ignored_without_overflow(void)
{
	char contents[64];
	char buffer[8];
	FILE *stream;

	contents[0] = ';';
	memset(contents + 1, 'c', 40);
	contents[41] = '\n';
	memcpy(contents + 42, "ok\n", 3);
	stream = stream_from_bytes(contents, 45);

	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, ";") == 0);
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "ok") == 0);
	fclose(stream);
}

static void
test_max_capacity_option_can_have_trailing_comment(void)
{
	static const char contents[] = "1234567; a long trailing comment\\nnext=ok\\n";
	char buffer[8];
	FILE *stream = stream_from_bytes(contents, sizeof(contents) - 1U);

	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "1234567") == 0);
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == 1);
	assert(strcmp(buffer, "next=ok") == 0);
	fclose(stream);
}

static void
test_comment_after_oversized_option_does_not_hide_overflow(void)
{
	static const char contents[] = "12345678;comment\n";
	char buffer[8];
	FILE *stream = stream_from_bytes(contents, sizeof(contents) - 1U);

	errno = 0;
	assert(xl2tpd_config_line_read(stream, buffer, sizeof(buffer)) == -1);
	assert(errno == EOVERFLOW);
	fclose(stream);
}

static void
test_invalid_arguments_are_rejected(void)
{
	char buffer[8];
	FILE *stream = tmpfile();

	assert(stream != NULL);
	errno = 0;
	assert(xl2tpd_config_line_read(NULL, buffer, sizeof(buffer)) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(xl2tpd_config_line_read(stream, NULL, sizeof(buffer)) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(xl2tpd_config_line_read(stream, buffer, 0) == -1);
	assert(errno == EINVAL);
	fclose(stream);
}

int
main(void)
{
	test_normal_lines_and_final_line_without_newline();
	test_largest_line_that_fits_is_accepted();
	test_embedded_nul_at_start_is_rejected_and_drained();
	test_embedded_nul_after_text_is_rejected();
	test_overlong_line_is_rejected_and_drained();
	test_long_trailing_comment_is_ignored_without_overflow();
	test_max_capacity_option_can_have_trailing_comment();
	test_comment_after_oversized_option_does_not_hide_overflow();
	test_invalid_arguments_are_rejected();
	puts("xl2tpd config-line framing regression: PASS");
	return 0;
}
