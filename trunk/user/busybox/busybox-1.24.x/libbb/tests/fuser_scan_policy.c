#include <assert.h>
#include <stdio.h>
#include <string.h>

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

static void
test_start_time_parser_handles_parentheses_in_comm(void)
{
	const char *record =
		"345 (worker) name) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 987654 1000 2\n";
	unsigned long long start_time = 0;
	assert(fuser_scan_parse_start_time(record, strlen(record), &start_time));
	assert(start_time == 987654ULL);
}

static void
test_start_time_parser_rejects_bad_records(void)
{
	const char *truncated =
		"345 (worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 ";
	const char *bad_pid =
		"abc (worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 987654 ";
	unsigned long long start_time = 0;
	assert(!fuser_scan_parse_start_time(truncated, strlen(truncated), &start_time));
	assert(!fuser_scan_parse_start_time(bad_pid, strlen(bad_pid), &start_time));
}

int
main(void)
{
	test_errors_override_partial_matches();
	test_signals_require_complete_positive_inventory();
	test_start_time_parser_handles_parentheses_in_comm();
	test_start_time_parser_rejects_bad_records();
	puts("BusyBox fuser incomplete-inventory and PID-generation policy regression: PASS");
	return 0;
}
