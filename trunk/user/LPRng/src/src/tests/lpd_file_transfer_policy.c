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

int
main(void)
{
	test_complete_write_is_success();
	test_failed_or_unexpected_write_results_fail_closed();
	test_timeout_fails_even_after_write_helper_success();
	puts("LPR control-file transfer write policy: PASS");
	return 0;
}
