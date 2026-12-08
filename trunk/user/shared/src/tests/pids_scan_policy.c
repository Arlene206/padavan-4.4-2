#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../pids_scan_policy.h"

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

int
main(void)
{
	test_only_vanished_process_errors_are_skippable();
	test_empty_stat_is_malformed_but_empty_cmdline_is_valid();
	puts("shared procps per-PID error classification regression: PASS");
	return 0;
}
