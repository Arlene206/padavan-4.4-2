#include <assert.h>
#include <stdio.h>

#include "fuser_scan_policy.h"

static void
test_errors_override_partial_matches(void)
{
	assert(fuser_scan_result_merge(FUSER_SCAN_EMPTY, FUSER_SCAN_EMPTY) == FUSER_SCAN_EMPTY);
	assert(fuser_scan_result_merge(FUSER_SCAN_EMPTY, FUSER_SCAN_MATCH) == FUSER_SCAN_MATCH);
	assert(fuser_scan_result_merge(FUSER_SCAN_MATCH, FUSER_SCAN_EMPTY) == FUSER_SCAN_MATCH);
	assert(fuser_scan_result_merge(FUSER_SCAN_MATCH, FUSER_SCAN_ERROR) == FUSER_SCAN_ERROR);
	assert(fuser_scan_result_merge(FUSER_SCAN_ERROR, FUSER_SCAN_MATCH) == FUSER_SCAN_ERROR);
	assert(fuser_scan_result_merge(FUSER_SCAN_EMPTY, FUSER_SCAN_ERROR) == FUSER_SCAN_ERROR);
}

static void
test_signals_require_complete_positive_inventory(void)
{
	assert(!fuser_scan_may_signal(FUSER_SCAN_ERROR));
	assert(!fuser_scan_may_signal(FUSER_SCAN_EMPTY));
	assert(fuser_scan_may_signal(FUSER_SCAN_MATCH));
}

int
main(void)
{
	test_errors_override_partial_matches();
	test_signals_require_complete_positive_inventory();
	puts("BusyBox fuser incomplete-inventory policy regression: PASS");
	return 0;
}
