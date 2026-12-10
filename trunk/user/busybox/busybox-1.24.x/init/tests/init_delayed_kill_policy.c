#include <assert.h>
#include <sys/types.h>

#include "init_delayed_kill_policy.h"

static const unsigned int expected_sleep_requests[] = { 8U, 5U, 2U };
static const unsigned int fake_sleep_results[] = { 5U, 2U, 0U };
static unsigned int fake_sleep_index;

unsigned int sleep(unsigned int seconds)
{
	assert(fake_sleep_index < 3U);
	assert(seconds == expected_sleep_requests[fake_sleep_index]);
	return fake_sleep_results[fake_sleep_index++];
}

static void test_interrupted_sleep_completes_the_remaining_delay(void)
{
	fake_sleep_index = 0;
	init_delayed_kill_wait(8U);
	assert(fake_sleep_index == 3U);
}

static void test_zero_delay_does_not_sleep(void)
{
	fake_sleep_index = 0;
	init_delayed_kill_wait(0U);
	assert(fake_sleep_index == 0U);
}

static void test_timer_child_pid_tracking(void)
{
	assert(init_delayed_kill_track_child_pid((pid_t)9876) == (pid_t)9876);
	assert(init_delayed_kill_track_child_pid((pid_t)0) == (pid_t)0);
	assert(init_delayed_kill_track_child_pid((pid_t)-1) == (pid_t)0);
}

static void test_only_matching_timer_child_reap_clears_tracking(void)
{
	assert(init_delayed_kill_after_reap((pid_t)9876, (pid_t)4321) == (pid_t)9876);
	assert(init_delayed_kill_after_reap((pid_t)9876, (pid_t)9876) == (pid_t)0);
	assert(init_delayed_kill_after_reap((pid_t)0, (pid_t)9876) == (pid_t)0);
}

static void test_same_positive_pid_generation_is_authorized(void)
{
	assert(init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, 1));
}

static void test_invalid_pid_is_never_authorized(void)
{
	assert(!init_delayed_kill_is_authorized((pid_t)0, 5678ULL, 1));
	assert(!init_delayed_kill_is_authorized((pid_t)-1, 5678ULL, 1));
}

static void test_missing_generation_snapshot_is_never_authorized(void)
{
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 0ULL, 1));
}

static void test_vanished_reused_or_unreadable_generation_is_skipped(void)
{
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, 0));
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, -1));
	assert(!init_delayed_kill_is_authorized((pid_t)1234, 5678ULL, 2));
}

int main(void)
{
	test_interrupted_sleep_completes_the_remaining_delay();
	test_timer_child_pid_tracking();
	test_only_matching_timer_child_reap_clears_tracking();
	test_zero_delay_does_not_sleep();
	test_same_positive_pid_generation_is_authorized();
	test_invalid_pid_is_never_authorized();
	test_missing_generation_snapshot_is_never_authorized();
	test_vanished_reused_or_unreadable_generation_is_skipped();
	return 0;
}
