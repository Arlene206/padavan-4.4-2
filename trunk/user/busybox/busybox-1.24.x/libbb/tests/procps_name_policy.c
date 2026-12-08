#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "procps_name_policy.h"

static void
test_matching_snapshot_is_authorized(void)
{
	errno = EIO;
	assert(procps_name_match_decide(1, 1, 1, 1, 1, 0) == 1);
	assert(errno == 0);
}

static void
test_exec_or_generation_changes_are_skipped(void)
{
	assert(procps_name_match_decide(1, 0, 1, 1, 1, 0) == 0);
	assert(procps_name_match_decide(1, 1, 0, 1, 1, 0) == 0);
	assert(procps_name_match_decide(1, 1, 1, 0, 1, 0) == 0);
	/* PID start_time is stable across execve; the current-name predicate
	 * must independently reject an executable/argv change. */
	assert(procps_name_match_decide(1, 1, 1, 1, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_argv0_execve_changes_are_skipped(void)
{
	/* mdev's discovery predicate is argv[0] basename, not comm. */
	assert(procps_name_match_decide(1, 1, 1, 0, 1, 0) == 0);
	assert(procps_name_match_decide(1, 1, 1, 1, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_vanished_process_is_skipped(void)
{
	errno = EACCES;
	assert(procps_name_match_decide(0, 0, 0, 0, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_incomplete_reads_fail_closed(void)
{
	assert(procps_name_match_decide(-1, 0, 0, 0, 0, EACCES) == -1);
	assert(errno == EACCES);
	assert(procps_name_match_decide(-1, 0, 0, 0, 0, 0) == -1);
	assert(errno == EIO);
}

static void
test_invalid_policy_inputs_fail_closed(void)
{
	assert(procps_name_match_decide(2, 1, 1, 1, 1, 0) == -1);
	assert(errno == EINVAL);
	assert(procps_name_match_decide(1, 2, 1, 1, 1, 0) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_matching_snapshot_is_authorized();
	test_exec_or_generation_changes_are_skipped();
	test_argv0_execve_changes_are_skipped();
	test_vanished_process_is_skipped();
	test_incomplete_reads_fail_closed();
	test_invalid_policy_inputs_fail_closed();
	puts("BusyBox killall current-name and PID-generation policy regression: PASS");
	return 0;
}
