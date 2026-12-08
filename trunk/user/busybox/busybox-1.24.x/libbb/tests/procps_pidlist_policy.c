#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "procps_pidlist_policy.h"
#include "timeout_parent_policy.h"

static void
test_scan_error_is_not_an_empty_result(void)
{
	pid_t empty[] = { 0 };
	pid_t matches[] = { 123, 456, 0 };

	assert(procps_pidlist_result(NULL) == PROCPS_PIDLIST_SCAN_ERROR);
	assert(procps_pidlist_result(empty) == PROCPS_PIDLIST_EMPTY);
	assert(procps_pidlist_result(matches) == PROCPS_PIDLIST_FOUND);
}

static void
test_pid_generation_decisions(void)
{
	errno = EIO;
	assert(procps_pid_generation_decide(1, 0) == PROCPS_PID_GENERATION_SIGNAL);
	assert(errno == 0);

	errno = EIO;
	assert(procps_pid_generation_decide(0, 0) == PROCPS_PID_GENERATION_SKIP);
	assert(errno == 0);

	assert(procps_pid_generation_decide(-1, EAGAIN) == PROCPS_PID_GENERATION_SKIP);
	assert(errno == 0);
	assert(procps_pid_generation_decide(-1, ENOENT) == PROCPS_PID_GENERATION_SKIP);
	assert(procps_pid_generation_decide(-1, ESRCH) == PROCPS_PID_GENERATION_SKIP);

	assert(procps_pid_generation_decide(-1, EACCES) == PROCPS_PID_GENERATION_ERROR);
	assert(errno == EACCES);
	assert(procps_pid_generation_decide(-1, 0) == PROCPS_PID_GENERATION_ERROR);
	assert(errno == EIO);
}



static void
test_timeout_parent_reuse_before_signal_is_skipped(void)
{
	unsigned int signal_count = 0;
	enum procps_pid_generation_decision decision;

	/* The original parent generation is present during the periodic poll. */
	decision = procps_pid_generation_decide(1, 0);
	assert(decision == PROCPS_PID_GENERATION_SIGNAL);

	/* PID 123 is reused after that poll; the final pre-signal read sees EAGAIN. */
	decision = procps_pid_generation_decide(-1, EAGAIN);
	if (decision == PROCPS_PID_GENERATION_SIGNAL)
		signal_count++;

	assert(decision == PROCPS_PID_GENERATION_SKIP);
	assert(signal_count == 0);
	assert(errno == 0);
}



static void
test_timeout_parent_start_time_parse(void)
{
	char max_text[32];
	char overflow_text[sizeof(unsigned long) * 3U + 2U];
	unsigned long start_time = 0;

	snprintf(max_text, sizeof(max_text), "%lu", (unsigned long)ULONG_MAX);
	errno = EIO;
	assert(timeout_parent_start_time_parse("0", &start_time) == 0);
	assert(start_time == 0);
	assert(errno == 0);
	assert(timeout_parent_start_time_parse(max_text, &start_time) == 0);
	assert(start_time == ULONG_MAX);

	assert(timeout_parent_start_time_parse(NULL, &start_time) == -1);
	assert(errno == EINVAL);
	assert(timeout_parent_start_time_parse("", &start_time) == -1);
	assert(errno == EINVAL);
	assert(timeout_parent_start_time_parse(" 1", &start_time) == -1);
	assert(errno == EINVAL);
	assert(timeout_parent_start_time_parse("\t1", &start_time) == -1);
	assert(errno == EINVAL);
	assert(timeout_parent_start_time_parse("-1", &start_time) == -1);
	assert(errno == EINVAL);
	assert(timeout_parent_start_time_parse("+1", &start_time) == -1);
	assert(errno == EINVAL);
	assert(timeout_parent_start_time_parse("12tail", &start_time) == -1);
	assert(errno == EINVAL);
	snprintf(overflow_text, sizeof(overflow_text), "%lu0", (unsigned long)ULONG_MAX);
	assert(timeout_parent_start_time_parse(overflow_text, &start_time) == -1);
	assert(errno == ERANGE);
	assert(timeout_parent_start_time_parse("1", NULL) == -1);
	assert(errno == EINVAL);
}


int
main(void)
{
	test_scan_error_is_not_an_empty_result();
	test_pid_generation_decisions();
	test_timeout_parent_reuse_before_signal_is_skipped();
	test_timeout_parent_start_time_parse();
	puts("BusyBox nullable PID-list and generation-fence regression: PASS");
	return 0;
}
