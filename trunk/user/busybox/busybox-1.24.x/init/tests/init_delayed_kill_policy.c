#include <assert.h>
#include <errno.h>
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

struct fake_wait_event {
	pid_t result;
	int error;
};

static struct fake_wait_event fake_wait_events[4];
static unsigned int fake_wait_event_count;
static unsigned int fake_wait_event_index;
static unsigned int fake_urgent_service_count;

static pid_t fake_waitpid(pid_t pid, int *status, int options)
{
	struct fake_wait_event event;

	assert(pid == (pid_t)9876);
	assert(status == NULL);
	assert(options == 0);
	assert(fake_wait_event_index < fake_wait_event_count);
	event = fake_wait_events[fake_wait_event_index++];
	errno = event.error;
	return event.result;
}

static void fake_service_urgent_signals(void)
{
	fake_urgent_service_count++;
}

static void set_fake_wait_event(unsigned int index, pid_t result, int error)
{
	fake_wait_events[index].result = result;
	fake_wait_events[index].error = error;
}

static void test_reap_services_urgent_events_after_each_eintr(void)
{
	fake_wait_event_count = 3;
	fake_wait_event_index = 0;
	fake_urgent_service_count = 0;
	set_fake_wait_event(0, (pid_t)-1, EINTR);
	set_fake_wait_event(1, (pid_t)-1, EINTR);
	set_fake_wait_event(2, (pid_t)9876, 0);
	assert(init_delayed_kill_reap_child((pid_t)9876, fake_waitpid,
		fake_service_urgent_signals) == 0);
	assert(fake_wait_event_index == 3);
	assert(fake_urgent_service_count == 2);
}

static void test_reap_accepts_already_reaped_child(void)
{
	fake_wait_event_count = 1;
	fake_wait_event_index = 0;
	fake_urgent_service_count = 0;
	set_fake_wait_event(0, (pid_t)-1, ECHILD);
	assert(init_delayed_kill_reap_child((pid_t)9876, fake_waitpid,
		fake_service_urgent_signals) == 0);
	assert(fake_wait_event_index == 1);
	assert(fake_urgent_service_count == 0);
}

static void test_reap_rejects_unexpected_child(void)
{
	fake_wait_event_count = 1;
	fake_wait_event_index = 0;
	set_fake_wait_event(0, (pid_t)1234, 0);
	assert(init_delayed_kill_reap_child((pid_t)9876, fake_waitpid,
		fake_service_urgent_signals) == EIO);
}

static void test_reap_preserves_wait_errors(void)
{
	fake_wait_event_count = 1;
	fake_wait_event_index = 0;
	set_fake_wait_event(0, (pid_t)-1, EACCES);
	assert(init_delayed_kill_reap_child((pid_t)9876, fake_waitpid,
		fake_service_urgent_signals) == EACCES);
}

static void test_reap_rejects_invalid_inputs(void)
{
	assert(init_delayed_kill_reap_child((pid_t)0, fake_waitpid,
		fake_service_urgent_signals) == EINVAL);
	assert(init_delayed_kill_reap_child((pid_t)9876, NULL,
		fake_service_urgent_signals) == EINVAL);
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
	test_reap_services_urgent_events_after_each_eintr();
	test_reap_accepts_already_reaped_child();
	test_reap_rejects_unexpected_child();
	test_reap_preserves_wait_errors();
	test_reap_rejects_invalid_inputs();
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
