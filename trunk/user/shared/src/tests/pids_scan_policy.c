#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../pids_scan_policy.h"

static void
test_numeric_ctype_is_safe_for_high_bit_bytes(void)
{
	char high_bit = (char)0xff;

	assert(pids_scan_numeric_char_is_alnum('0'));
	assert(pids_scan_numeric_char_is_alnum('a'));
	assert(pids_scan_numeric_char_is_alnum('Z'));
	assert(!pids_scan_numeric_char_is_alnum('/'));
	assert(!pids_scan_numeric_char_is_alnum(high_bit));
	assert(!pids_scan_numeric_char_is_alnum(0));
}

static void
test_only_vanished_process_errors_are_skippable(void)
{
	assert(pids_scan_classify_read(-1, ENOENT, 0) == PIDS_SCAN_READ_VANISHED);
	assert(pids_scan_classify_read(-1, ESRCH, 1) == PIDS_SCAN_READ_VANISHED);
	assert(pids_scan_classify_read(-1, EACCES, 0) == PIDS_SCAN_READ_ERROR);
	assert(pids_scan_classify_read(-1, EPERM, 0) == PIDS_SCAN_READ_ERROR);
	assert(pids_scan_classify_read(-1, EIO, 0) == PIDS_SCAN_READ_ERROR);
	assert(pids_scan_classify_read(-1, EINTR, 0) == PIDS_SCAN_READ_ERROR);
	assert(pids_scan_classify_read(-1, ENOMEM, 0) == PIDS_SCAN_READ_ERROR);
	assert(pids_scan_classify_read(-1, 0, 0) == PIDS_SCAN_READ_ERROR);
}

static void
test_empty_stat_is_malformed_but_empty_cmdline_is_valid(void)
{
	assert(pids_scan_classify_read(0, 0, 0) == PIDS_SCAN_READ_ERROR);
	assert(pids_scan_classify_read(0, 0, 1) == PIDS_SCAN_READ_EMPTY);
	assert(pids_scan_classify_read(1, 0, 0) == PIDS_SCAN_READ_DATA);
	assert(pids_scan_classify_read(1, EIO, 1) == PIDS_SCAN_READ_DATA);
}

static DIR *expected_close_dir;
static int fake_close_result;
static int fake_close_error;
static unsigned int fake_close_calls;

static int
fake_closedir(DIR *dir)
{
	assert(dir == expected_close_dir);
	++fake_close_calls;
	assert(closedir(dir) == 0);
	errno = fake_close_error;
	return fake_close_result;
}

static DIR *
open_close_test_directory(void)
{
	DIR *dir = opendir(".");
	assert(dir != NULL);
	expected_close_dir = dir;
	fake_close_calls = 0;
	return dir;
}

static void
test_procps_iterator_close_errors(void)
{
	DIR *dir;

	dir = open_close_test_directory();
	fake_close_result = -1;
	fake_close_error = EACCES;
	assert(pids_scan_close_directory(&dir, fake_closedir, 0) == EACCES);
	assert(dir == NULL && fake_close_calls == 1);

	dir = open_close_test_directory();
	fake_close_result = -1;
	fake_close_error = 0;
	assert(pids_scan_close_directory(&dir, fake_closedir, 0) == EIO);
	assert(dir == NULL && fake_close_calls == 1);

	dir = open_close_test_directory();
	fake_close_result = -1;
	fake_close_error = EACCES;
	assert(pids_scan_close_directory(&dir, fake_closedir, EPROTO) == EPROTO);
	assert(dir == NULL && fake_close_calls == 1);

	dir = open_close_test_directory();
	fake_close_result = 0;
	fake_close_error = 0;
	assert(pids_scan_close_directory(&dir, fake_closedir, 0) == 0);
	assert(dir == NULL && fake_close_calls == 1);
	assert(pids_scan_close_directory(&dir, fake_closedir, EIO) == EIO);
	assert(fake_close_calls == 1);

	dir = open_close_test_directory();
	assert(pids_scan_close_directory(NULL, fake_closedir, 0) == EINVAL);
	assert(pids_scan_close_directory(&dir, NULL, 0) == EINVAL);
	assert(dir == expected_close_dir && fake_close_calls == 0);
	assert(closedir(dir) == 0);
}

int
main(void)
{
	test_numeric_ctype_is_safe_for_high_bit_bytes();
	test_only_vanished_process_errors_are_skippable();
	test_empty_stat_is_malformed_but_empty_cmdline_is_valid();
	test_procps_iterator_close_errors();
	puts("shared procps per-PID and iterator close regression: PASS");
	return 0;
}
