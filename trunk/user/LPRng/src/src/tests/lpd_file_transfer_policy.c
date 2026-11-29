#include <assert.h>
#include <stdio.h>

#include "lpd_file_transfer_policy.h"

static void
test_complete_write_is_success(void)
{
	assert(!lpd_file_transfer_write_failed(0, 0));
}

static void
test_failed_or_unexpected_write_results_fail_closed(void)
{
	assert(lpd_file_transfer_write_failed(-1, 0));
	assert(lpd_file_transfer_write_failed(-2, 0));
	assert(lpd_file_transfer_write_failed(1, 0));
}

static void
test_timeout_fails_even_after_write_helper_success(void)
{
	assert(lpd_file_transfer_write_failed(0, 1));
	assert(lpd_file_transfer_write_failed(-1, 1));
}

static void
test_file_length_parser_accepts_unsigned_decimal_counts(void)
{
	const char *filename;
	double length = -1.0;

	assert(lpd_parse_file_length("123 control", &filename, &length) == 1);
	assert(length == 123.0);
	assert(*filename == ' ');
	assert(lpd_parse_file_length("  0 data", &filename, &length) == 1);
	assert(length == 0.0);
	assert(*filename == ' ');
	assert(lpd_parse_file_length("9007199254740991 data", &filename,
	                             &length) == 1);
	assert(length == LPD_MAX_EXACT_FILE_LENGTH);
}

static void
test_file_length_parser_rejects_ambiguous_numeric_forms(void)
{
	const char *filename;
	double length = 77.0;
	const char *invalid[] = {
		"1.5 data", "1e3 data", "0x10 data", "12junk data",
		"-1 data", "+1 data", "NaN data", "Infinity data",
		"9007199254740992 data", NULL
	};
	unsigned int i;

	for (i = 0; invalid[i] != NULL; ++i) {
		errno = 0;
		assert(lpd_parse_file_length(invalid[i], &filename, &length) == -1);
		assert(length == 77.0);
	}
}

static void
test_file_length_parser_distinguishes_non_length_commands(void)
{
	const char *filename = NULL;
	double length = 19.0;

	const char *commands[] = { "", "n", "i", "x", NULL };
	unsigned int i;

	assert(lpd_parse_file_length("printer-name", &filename, &length) == 0);
	assert(filename != NULL && *filename == 'p');
	for (i = 0; commands[i] != NULL; ++i)
		assert(lpd_parse_file_length(commands[i], &filename, &length) == 0);
	assert(length == 19.0);
	assert(lpd_parse_file_length("   ", &filename, &length) == 0);
}

static void
test_cumulative_job_length_is_bounded(void)
{
	double total = 0.0;

	assert(lpd_file_job_size_add(100.0, 200.0, &total) == 0);
	assert(total == 300.0);
	assert(lpd_file_job_size_add(LPD_MAX_EXACT_FILE_LENGTH, 1.0,
	                             &total) == -1);
	assert(total == 300.0);
	assert(lpd_file_job_size_add(0.0, -1.0, &total) == -1);
}

int
main(void)
{
	test_complete_write_is_success();
	test_failed_or_unexpected_write_results_fail_closed();
	test_timeout_fails_even_after_write_helper_success();
	test_file_length_parser_accepts_unsigned_decimal_counts();
	test_file_length_parser_rejects_ambiguous_numeric_forms();
	test_file_length_parser_distinguishes_non_length_commands();
	test_cumulative_job_length_is_bounded();
	puts("LPR control-file transfer write policy: PASS");
	return 0;
}
