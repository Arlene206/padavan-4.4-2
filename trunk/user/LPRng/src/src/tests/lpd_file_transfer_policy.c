#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lpd_file_transfer_policy.h"

struct write_script {
	const int *actions;
	size_t action_count;
	size_t next_action;
	unsigned char output[64];
	size_t output_length;
};
static struct write_script *active_script;

struct read_script {
	const int *actions;
	size_t action_count;
	size_t next_action;
	const unsigned char *input;
	size_t input_length;
	size_t input_offset;
};
static struct read_script *active_read_script;

static ssize_t
scripted_read(int fd, void *buffer, size_t length)
{
	struct read_script *script = active_read_script;
	int action;

	(void)fd;
	assert(script != NULL);
	assert(script->next_action < script->action_count);
	action = script->actions[script->next_action++];
	if (action < 0) {
		errno = -action;
		return -1;
	}
	if (action == 0)
		return 0;
	if ((size_t)action > length ||
	    script->input_offset > script->input_length ||
	    (size_t)action > script->input_length - script->input_offset) {
		errno = EIO;
		return -1;
	}
	memcpy(buffer, script->input + script->input_offset, (size_t)action);
	script->input_offset += (size_t)action;
	return (ssize_t)action;
}

static ssize_t
scripted_write(int fd, const void *buffer, size_t length)
{
	struct write_script *script = active_script;
	int action;
	(void)fd;
	assert(script != NULL);
	assert(script->next_action < script->action_count);
	action = script->actions[script->next_action++];
	if (action < 0) {
		errno = -action;
		return -1;
	}
	if (action > 0 && (size_t)action <= length) {
		assert(script->output_length + (size_t)action <= sizeof(script->output));
		memcpy(script->output + script->output_length, buffer, (size_t)action);
		script->output_length += (size_t)action;
	}
	return action;
}

static void
test_copy_stream_retries_and_preserves_exact_payload(void)
{
	const int read_actions[] = { -EINTR, 3, 2, 0 };
	const int write_actions[] = { -EINTR, 2, 1, 1, 1 };
	const unsigned char input[] = "hello";
	char buffer[4];
	struct read_script read_script = {
		read_actions, sizeof(read_actions) / sizeof(read_actions[0]),
		0, input, sizeof(input) - 1, 0
	};
	struct write_script write_script = {
		write_actions, sizeof(write_actions) / sizeof(write_actions[0]),
		0, {0}, 0
	};

	active_read_script = &read_script;
	active_script = &write_script;
	assert(lpd_file_transfer_copy_stream(7, 8, buffer, sizeof(buffer),
					     scripted_read, scripted_write) == 0);
	active_read_script = NULL;
	active_script = NULL;
	assert(read_script.next_action == 4);
	assert(write_script.next_action == 5);
	assert(write_script.output_length == sizeof(input) - 1);
	assert(memcmp(write_script.output, input, sizeof(input) - 1) == 0);
}

static void
test_copy_stream_fails_after_partial_data_on_source_error(void)
{
	const int read_actions[] = { 3, -EIO };
	const int write_actions[] = { 3 };
	const unsigned char input[] = "abc";
	char buffer[4];
	struct read_script read_script = {
		read_actions, 2, 0, input, sizeof(input) - 1, 0
	};
	struct write_script write_script = { write_actions, 1, 0, {0}, 0 };

	active_read_script = &read_script;
	active_script = &write_script;
	errno = 0;
	assert(lpd_file_transfer_copy_stream(7, 8, buffer, sizeof(buffer),
					     scripted_read, scripted_write) == -1);
	active_read_script = NULL;
	active_script = NULL;
	assert(errno == EIO);
	assert(read_script.next_action == 2);
	assert(write_script.output_length == 3);
	assert(memcmp(write_script.output, input, 3) == 0);
}

static void
test_copy_stream_rejects_persistent_read_eintr(void)
{
	const int read_actions[] = {
		-EINTR, -EINTR, -EINTR, -EINTR, -EINTR,
		-EINTR, -EINTR, -EINTR, -EINTR
	};
	char buffer[4];
	struct read_script read_script = {
		read_actions, sizeof(read_actions) / sizeof(read_actions[0]),
		0, NULL, 0, 0
	};
	struct write_script write_script = { NULL, 0, 0, {0}, 0 };

	active_read_script = &read_script;
	active_script = &write_script;
	errno = 0;
	assert(lpd_file_transfer_copy_stream(7, 8, buffer, sizeof(buffer),
					     scripted_read, scripted_write) == -1);
	active_read_script = NULL;
	active_script = NULL;
	assert(errno == EINTR);
	assert(read_script.next_action == 9);
	assert(write_script.output_length == 0);
}

static void
test_copy_stream_rejects_zero_progress_destination(void)
{
	const int read_actions[] = { 3 };
	const int write_actions[] = { 0 };
	const unsigned char input[] = "abc";
	char buffer[4];
	struct read_script read_script = { read_actions, 1, 0, input, 3, 0 };
	struct write_script write_script = { write_actions, 1, 0, {0}, 0 };

	active_read_script = &read_script;
	active_script = &write_script;
	errno = 0;
	assert(lpd_file_transfer_copy_stream(7, 8, buffer, sizeof(buffer),
					     scripted_read, scripted_write) == -1);
	active_read_script = NULL;
	active_script = NULL;
	assert(errno == EIO);
	assert(read_script.next_action == 1);
	assert(write_script.next_action == 1);
}

static void
test_partial_writes_complete_exact_payload(void)
{
	const int actions[] = {2, 1, 3};
	const char payload[] = "abcdef";
	struct write_script script = {actions, 3, 0, {0}, 0};
	active_script = &script;
	assert(lpd_file_transfer_write_all(1, payload, sizeof(payload)-1,
					   scripted_write) == 0);
	active_script = NULL;
	assert(script.next_action == 3);
	assert(script.output_length == sizeof(payload)-1);
	assert(memcmp(script.output, payload, sizeof(payload)-1) == 0);
}

static void
test_eintr_retries_are_bounded_and_reset_after_progress(void)
{
	const int actions[] = {-EINTR, 2, -EINTR, 4};
	const char payload[] = "abcdef";
	struct write_script script = {actions, 4, 0, {0}, 0};
	active_script = &script;
	assert(lpd_file_transfer_write_all(1, payload, sizeof(payload)-1,
					   scripted_write) == 0);
	active_script = NULL;
	assert(script.next_action == 4);
	assert(script.output_length == sizeof(payload)-1);
}

static void
test_eintr_storm_fails_after_retry_limit(void)
{
	const int actions[] = {-EINTR, -EINTR, -EINTR, -EINTR, -EINTR,
			       -EINTR, -EINTR, -EINTR, -EINTR};
	const char payload[] = "x";
	struct write_script script = {actions, 9, 0, {0}, 0};
	errno = 0;
	active_script = &script;
	assert(lpd_file_transfer_write_all(1, payload, 1, scripted_write) == -1);
	active_script = NULL;
	assert(errno == EINTR && script.next_action == 9);
}

static void
test_zero_progress_fails_immediately(void)
{
	const int actions[] = {0, 1};
	const char payload[] = "x";
	struct write_script script = {actions, 2, 0, {0}, 0};
	errno = 0;
	active_script = &script;
	assert(lpd_file_transfer_write_all(1, payload, 1, scripted_write) == -1);
	active_script = NULL;
	assert(errno == EIO && script.next_action == 1);
}

static void
test_non_eintr_error_is_preserved(void)
{
	const int actions[] = {2, -EACCES};
	const char payload[] = "abcd";
	struct write_script script = {actions, 2, 0, {0}, 0};
	errno = 0;
	active_script = &script;
	assert(lpd_file_transfer_write_all(1, payload, 4, scripted_write) == -1);
	active_script = NULL;
	assert(errno == EACCES && script.output_length == 2);
}

static void
test_impossible_overreported_write_fails(void)
{
	const int actions[] = {7};
	const char payload[] = "abc";
	struct write_script script = {actions, 1, 0, {0}, 0};
	errno = 0;
	active_script = &script;
	assert(lpd_file_transfer_write_all(1, payload, 3, scripted_write) == -1);
	active_script = NULL;
	assert(errno == EIO);
}

static void
test_empty_and_invalid_write_arguments(void)
{
	const int actions[] = {1};
	const char payload[] = "x";
	struct write_script script = {actions, 1, 0, {0}, 0};
	assert(lpd_file_transfer_write_all(3, NULL, 0, scripted_write) == 0);
	assert(lpd_file_transfer_write_all(-1, payload, 1, scripted_write) == -1);
	assert(errno == EINVAL);
	assert(lpd_file_transfer_write_all(3, payload, 1, NULL) == -1);
	assert(errno == EINVAL && script.next_action == 0);
}

static void
test_receive_line_status_and_eof_are_distinguished(void)
{
	assert(lpd_file_transfer_line_result(0, 0) ==
	       LPD_FILE_TRANSFER_LINE_EOF);
	assert(lpd_file_transfer_line_result(0, 1) ==
	       LPD_FILE_TRANSFER_LINE_DATA);
	assert(lpd_file_transfer_line_result(0, 127) ==
	       LPD_FILE_TRANSFER_LINE_DATA);

	/* A failed or truncated line is never an orderly job-stream EOF. */
	assert(lpd_file_transfer_line_result(1, 0) ==
	       LPD_FILE_TRANSFER_LINE_ERROR);
	assert(lpd_file_transfer_line_result(1, 12) ==
	       LPD_FILE_TRANSFER_LINE_ERROR);
	assert(lpd_file_transfer_line_result(-1, 0) ==
	       LPD_FILE_TRANSFER_LINE_ERROR);
	errno = 0;
	assert(lpd_file_transfer_line_result(0, -1) ==
	       LPD_FILE_TRANSFER_LINE_ERROR);
	assert(errno == EINVAL);
}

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
test_unknown_length_read_distinguishes_eof_from_io_errors(void)
{
	assert(!lpd_file_transfer_read_failed(0, 0, 0));
	assert(lpd_file_transfer_read_failed(-1, 0, 0));
	assert(lpd_file_transfer_read_failed(-2, 0, 0));
}

static void
test_exact_length_read_rejects_eof_and_all_modes_reject_timeout(void)
{
	assert(lpd_file_transfer_read_failed(0, 0, 1));
	assert(!lpd_file_transfer_read_failed(1, 0, 1));
	assert(lpd_file_transfer_read_failed(1, 1, 1));
	assert(lpd_file_transfer_read_failed(0, 1, 0));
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
	test_receive_line_status_and_eof_are_distinguished();
	test_copy_stream_retries_and_preserves_exact_payload();
	test_copy_stream_fails_after_partial_data_on_source_error();
	test_copy_stream_rejects_persistent_read_eintr();
	test_copy_stream_rejects_zero_progress_destination();
	test_complete_write_is_success();
	test_failed_or_unexpected_write_results_fail_closed();
	test_timeout_fails_even_after_write_helper_success();
	test_unknown_length_read_distinguishes_eof_from_io_errors();
	test_exact_length_read_rejects_eof_and_all_modes_reject_timeout();
	test_partial_writes_complete_exact_payload();
	test_eintr_retries_are_bounded_and_reset_after_progress();
	test_eintr_storm_fails_after_retry_limit();
	test_zero_progress_fails_immediately();
	test_non_eintr_error_is_preserved();
	test_impossible_overreported_write_fails();
	test_empty_and_invalid_write_arguments();
	test_file_length_parser_accepts_unsigned_decimal_counts();
	test_file_length_parser_rejects_ambiguous_numeric_forms();
	test_file_length_parser_distinguishes_non_length_commands();
	test_cumulative_job_length_is_bounded();
	puts("LPR control-file transfer write policy: PASS");
	return 0;
}
