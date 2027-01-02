#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "procps_pidlist_policy.h"
#include "timeout_parent_policy.h"

struct pidlist_realloc_test_state {
	int calls;
	size_t requested_bytes;
	void *expected_items;
	int fail;
	int failure_errno;
};

static struct pidlist_realloc_test_state pidlist_realloc_state;

static void
reset_pidlist_realloc(void *expected_items, int fail, int failure_errno)
{
	pidlist_realloc_state.calls = 0;
	pidlist_realloc_state.requested_bytes = 0;
	pidlist_realloc_state.expected_items = expected_items;
	pidlist_realloc_state.fail = fail;
	pidlist_realloc_state.failure_errno = failure_errno;
}

static void *
scripted_pidlist_realloc(void *items, size_t bytes)
{
	pidlist_realloc_state.calls++;
	pidlist_realloc_state.requested_bytes = bytes;
	assert(items == pidlist_realloc_state.expected_items);
	if (pidlist_realloc_state.fail) {
		if (pidlist_realloc_state.failure_errno != 0)
			errno = pidlist_realloc_state.failure_errno;
		return NULL;
	}
	return realloc(items, bytes);
}

static void
test_pidlist_vector_growth_and_zero_fill(void)
{
	int *items = NULL;
	size_t i;

	reset_pidlist_realloc(NULL, 0, 0);
	errno = EDOM;
	items = procps_pidlist_vector_grow_with(
		items, 0, sizeof(*items), 4U, scripted_pidlist_realloc);
	assert(items != NULL);
	assert(pidlist_realloc_state.calls == 1);
	assert(pidlist_realloc_state.requested_bytes == 5U * sizeof(*items));
	assert(errno == EDOM);
	for (i = 0; i < 5U; i++)
		assert(items[i] == 0);

	items[0] = 123;
	pidlist_realloc_state.expected_items = items;
	errno = EBUSY;
	assert(procps_pidlist_vector_grow_with(
		items, 1, sizeof(*items), 4U, scripted_pidlist_realloc) == items);
	assert(pidlist_realloc_state.calls == 1);
	assert(errno == EBUSY);
	free(items);
}

static void
test_pidlist_vector_growth_failure_preserves_old_buffer(void)
{
	int *items = malloc(5U * sizeof(*items));
	void *grown;

	assert(items != NULL);
	items[0] = 456;
	reset_pidlist_realloc(items, 1, ENOMEM);
	grown = procps_pidlist_vector_grow_with(
		items, 4, sizeof(*items), 4U, scripted_pidlist_realloc);
	assert(grown == NULL);
	assert(errno == ENOMEM);
	assert(pidlist_realloc_state.calls == 1);
	assert(pidlist_realloc_state.requested_bytes == 9U * sizeof(*items));
	assert(items[0] == 456);
	free(items);
}

static void
test_pidlist_vector_growth_failure_without_errno_uses_enomem(void)
{
	int *items = malloc(5U * sizeof(*items));

	assert(items != NULL);
	items[0] = 789;
	reset_pidlist_realloc(items, 1, 0);
	errno = EBUSY;
	assert(procps_pidlist_vector_grow_with(
		items, 4, sizeof(*items), 4U, scripted_pidlist_realloc) == NULL);
	assert(errno == ENOMEM);
	assert(items[0] == 789);
	free(items);
}

static void
test_pidlist_vector_growth_rejects_overflow(void)
{
	reset_pidlist_realloc(NULL, 0, 0);
	errno = 0;
	assert(procps_pidlist_vector_grow_with(
		NULL, 0, (size_t)-1 / 4U, 4U,
		scripted_pidlist_realloc) == NULL);
	assert(errno == EOVERFLOW);
	assert(pidlist_realloc_state.calls == 0);

	assert(procps_pidlist_vector_grow_with(
		NULL, 0, 1U, (size_t)-1,
		scripted_pidlist_realloc) == NULL);
	assert(errno == EOVERFLOW);
	assert(pidlist_realloc_state.calls == 0);
}

static void
test_pidlist_vector_growth_rejects_invalid_arguments(void)
{
	reset_pidlist_realloc(NULL, 0, 0);
	assert(procps_pidlist_vector_grow_with(
		NULL, 0, 0, 4U, scripted_pidlist_realloc) == NULL);
	assert(errno == EINVAL);
	assert(procps_pidlist_vector_grow_with(
		NULL, 0, sizeof(pid_t), 0, scripted_pidlist_realloc) == NULL);
	assert(errno == EINVAL);
	assert(procps_pidlist_vector_grow_with(
		NULL, 0, sizeof(pid_t), 4U, NULL) == NULL);
	assert(errno == EINVAL);
	assert(procps_pidlist_vector_grow_with(
		NULL, 1, sizeof(pid_t), 4U, scripted_pidlist_realloc) == NULL);
	assert(errno == EINVAL);
	assert(pidlist_realloc_state.calls == 0);
}

static void
test_killall_rejects_an_empty_procfs_inventory(void)
{
	errno = 0;
	assert(procps_killall_inventory_is_complete(0, 1));
	assert(errno == 0);
	assert(!procps_killall_inventory_is_complete(0, 0));
	assert(errno == EIO);
	errno = EACCES;
	assert(!procps_killall_inventory_is_complete(EACCES, 1));
	assert(errno == EACCES);
}

static void
test_killall_self_match_does_not_prove_inventory_complete(void)
{
	/* killall matching itself cannot prove other procfs entries are visible. */
	errno = 0;
	assert(!procps_killall_inventory_is_complete(0, 0));
	assert(errno == EIO);
	/* Keep the historical self-match result after a complete scan. */
	assert(procps_killall_name_result(0, 0, 1) == 0);
}

static void
test_killall_self_match_survives_candidate_exit_races(void)
{
	assert(procps_killall_name_result(0, 0, 1) == 0);
	assert(procps_killall_name_result(0, 0, 0) == 1);
	assert(procps_killall_name_result(1, 0, 0) == 0);
	assert(procps_killall_name_result(0, 2, 1) == 2);
	assert(procps_killall_name_result(1, 3, 1) == 3);
}


static void
test_inventory_ignores_pid1_and_the_current_process(void)
{
	assert(!procps_pidlist_inventory_counts_pid(1, 42));
	assert(!procps_pidlist_inventory_counts_pid(42, 42));
	assert(!procps_pidlist_inventory_counts_pid(0, 42));
	assert(procps_pidlist_inventory_counts_pid(43, 42));
}

static void
test_empty_procfs_inventory_is_not_an_empty_match_result(void)
{
	assert(procps_pidlist_inventory_is_complete(0, 1));
	assert(!procps_pidlist_inventory_is_complete(0, 0));
	assert(!procps_pidlist_inventory_is_complete(EIO, 1));
	assert(!procps_pidlist_inventory_is_complete(EACCES, 0));
}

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
	char overflow_text[sizeof(unsigned long long) * 3U + 2U];
	unsigned long long start_time = 0;

	snprintf(max_text, sizeof(max_text), "%llu", (unsigned long long)ULLONG_MAX);
	errno = EIO;
	assert(timeout_parent_start_time_parse("0", &start_time) == 0);
	assert(start_time == 0);
	assert(errno == 0);
	assert(timeout_parent_start_time_parse(max_text, &start_time) == 0);
	assert(start_time == ULLONG_MAX);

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
	snprintf(overflow_text, sizeof(overflow_text), "%llu0", (unsigned long long)ULLONG_MAX);
	assert(timeout_parent_start_time_parse(overflow_text, &start_time) == -1);
	assert(errno == ERANGE);
	assert(timeout_parent_start_time_parse("1", NULL) == -1);
	assert(errno == EINVAL);
}


int
main(void)
{
	test_pidlist_vector_growth_and_zero_fill();
	test_pidlist_vector_growth_failure_preserves_old_buffer();
	test_pidlist_vector_growth_failure_without_errno_uses_enomem();
	test_pidlist_vector_growth_rejects_overflow();
	test_pidlist_vector_growth_rejects_invalid_arguments();
	test_scan_error_is_not_an_empty_result();
	test_inventory_ignores_pid1_and_the_current_process();
	test_empty_procfs_inventory_is_not_an_empty_match_result();
	test_killall_rejects_an_empty_procfs_inventory();
	test_killall_self_match_does_not_prove_inventory_complete();
	test_killall_self_match_survives_candidate_exit_races();
	test_pid_generation_decisions();
	test_timeout_parent_reuse_before_signal_is_skipped();
	test_timeout_parent_start_time_parse();
	puts("BusyBox nullable PID-list and generation-fence regression: PASS");
	return 0;
}
