#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "text_file_compare_policy.h"

static FILE *
stream_with_text(const char *text)
{
	FILE *stream = tmpfile();

	assert(stream != NULL);
	assert(fputs(text, stream) >= 0);
	assert(fflush(stream) == 0);
	rewind(stream);
	return stream;
}

static void
test_equal_and_different_streams(void)
{
	char left_buffer[32], right_buffer[32];
	FILE *left = stream_with_text("same\nsecond line\n");
	FILE *right = stream_with_text("same\nsecond line\n");

	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 sizeof(left_buffer)) == 0);
	assert(fclose(left) == 0);
	assert(fclose(right) == 0);

	left = stream_with_text("prefix-left\n");
	right = stream_with_text("prefix-right\n");
	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 sizeof(left_buffer)) == 1);
	assert(fclose(left) == 0);
	assert(fclose(right) == 0);

	left = stream_with_text("one line\n");
	right = stream_with_text("one line\nextra\n");
	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 sizeof(left_buffer)) == 1);
	assert(fclose(left) == 0);
	assert(fclose(right) == 0);
}

static void
test_read_error_is_not_equal_eof(void)
{
	char directory_template[] = "/tmp/.text-compare-dir.XXXXXX";
	char left_buffer[32], right_buffer[32];
	char *directory = mkdtemp(directory_template);
	FILE *left, *right;

	assert(directory != NULL);
	left = fopen(directory, "r");
	right = fopen(directory, "r");
	assert(left != NULL && right != NULL);

	errno = 0;
	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 sizeof(left_buffer)) == -1);
	assert(errno == EISDIR || errno == EIO);
	assert(ferror(left) || ferror(right));

	assert(fclose(left) == 0);
	assert(fclose(right) == 0);
	assert(rmdir(directory) == 0);
}

static void
test_invalid_arguments_fail_closed(void)
{
	char left_buffer[8], right_buffer[8];
	FILE *left = stream_with_text("x");
	FILE *right = stream_with_text("x");

	errno = 0;
	assert(text_file_compare_streams(NULL, right, left_buffer, right_buffer,
					 sizeof(left_buffer)) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 0U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 1U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(text_file_compare_streams(left, right, left_buffer, right_buffer,
					 (size_t)INT_MAX + 1U) == -1);
	assert(errno == EOVERFLOW);

	assert(fclose(left) == 0);
	assert(fclose(right) == 0);
}

int
main(void)
{
	test_equal_and_different_streams();
	test_read_error_is_not_equal_eof();
	test_invalid_arguments_fail_closed();
	puts("Text file comparison read-error policy: PASS");
	return 0;
}
