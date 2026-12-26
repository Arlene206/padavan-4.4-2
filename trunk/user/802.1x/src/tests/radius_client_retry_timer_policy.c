#include <assert.h>
#include <stdio.h>

#include "../radius_client_retry_timer_policy.h"


struct timer_registry {
	int pending;
	int cancel_calls;
	int register_calls;
	int cancel_result;
	int register_result;
	unsigned int registered_delay;
};

static int cancel_timer(void *context)
{
	struct timer_registry *registry = context;

	registry->cancel_calls++;
	if (registry->cancel_result < 0)
		return registry->cancel_result;
	registry->pending = 0;
	return 0;
}

static int register_timer(unsigned int delay, void *context)
{
	struct timer_registry *registry = context;

	registry->register_calls++;
	registry->registered_delay = delay;
	if (registry->register_result < 0)
		return registry->register_result;
	registry->pending++;
	return 0;
}

static void test_retry_clock_failure_is_detected(void)
{
	assert(radius_client_retry_clock_read_succeeded((time_t)0));
	assert(radius_client_retry_clock_read_succeeded((time_t)1));
	assert(!radius_client_retry_clock_read_succeeded((time_t)-1));
}

static void test_response_callback_replaces_stale_timeout(void)
{
	struct timer_registry registry = { 2, 0, 0, 0, 0, 0 };

	/* One old timeout plus one callback-created timeout collapse to one. */
	assert(radius_client_retry_timer_reschedule_with(
		1, 3, cancel_timer, register_timer, &registry) == 0);
	assert(registry.cancel_calls == 1);
	assert(registry.register_calls == 1);
	assert(registry.pending == 1);
	assert(registry.registered_delay == 3);
}

static void test_new_request_shortens_backoff_timeout(void)
{
	struct timer_registry registry = { 1, 0, 0, 0, 0, 0 };

	/* Replace the old backoff timer with the new request's one-second deadline. */
	assert(radius_client_retry_timer_reschedule_with(
		1, 1, cancel_timer, register_timer, &registry) == 0);
	assert(registry.cancel_calls == 1);
	assert(registry.register_calls == 1);
	assert(registry.pending == 1);
	assert(registry.registered_delay == 1);
}

static void test_identifier_reuse_prune_cancels_old_timeout(void)
{
	struct timer_registry registry = { 1, 0, 0, 0, 0, 0 };

	assert(radius_client_retry_timer_reschedule_with(
		0, 0, cancel_timer, register_timer, &registry) == 0);
	assert(registry.cancel_calls == 1);
	assert(registry.register_calls == 0);
	assert(registry.pending == 0);
}

static void test_reschedule_propagates_cancel_failure(void)
{
	struct timer_registry registry = { 1, 0, 0, -1, 0, 0 };

	assert(radius_client_retry_timer_reschedule_with(
		1, 2, cancel_timer, register_timer, &registry) == -1);
	assert(registry.cancel_calls == 1);
	assert(registry.register_calls == 0);
}

static void test_reschedule_propagates_register_failure(void)
{
	struct timer_registry registry = { 1, 0, 0, 0, -1, 0 };

	assert(radius_client_retry_timer_reschedule_with(
		1, 4, cancel_timer, register_timer, &registry) == -1);
	assert(registry.cancel_calls == 1);
	assert(registry.register_calls == 1);
	assert(registry.pending == 0);
	assert(registry.registered_delay == 4);
}

static void test_reschedule_rejects_invalid_callbacks(void)
{
	struct timer_registry registry = { 1, 0, 0, 0, 0, 0 };

	assert(radius_client_retry_timer_reschedule_with(
		1, 0, NULL, register_timer, &registry) == -1);
	assert(radius_client_retry_timer_reschedule_with(
		1, 0, cancel_timer, NULL, &registry) == -1);
	assert(registry.cancel_calls == 0);
	assert(registry.register_calls == 0);
}

static void test_reschedule_rejects_non_boolean_queue_state(void)
{
	struct timer_registry registry = { 1, 0, 0, 0, 0, 0 };

	assert(radius_client_retry_timer_reschedule_with(
		2, 0, cancel_timer, register_timer, &registry) == -1);
	assert(registry.cancel_calls == 0);
	assert(registry.register_calls == 0);
}

int
main(void)
{
	assert(radius_client_retry_schedule_action(0, 0) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_KEEP);
	assert(radius_client_retry_schedule_action(0, 1) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_KEEP);
	assert(radius_client_retry_schedule_action(-1, 0) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_DROP_NEW);
	assert(radius_client_retry_schedule_action(-1, 1) ==
	       RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING);

	assert(radius_client_pending_count_after_remove(5) == 4);
	assert(radius_client_pending_count_after_remove(1) == 0);
	assert(radius_client_pending_count_after_remove(0) == 0);
	test_retry_clock_failure_is_detected();
	test_response_callback_replaces_stale_timeout();
	test_new_request_shortens_backoff_timeout();
	test_identifier_reuse_prune_cancels_old_timeout();
	test_reschedule_propagates_cancel_failure();
	test_reschedule_propagates_register_failure();
	test_reschedule_rejects_invalid_callbacks();
	test_reschedule_rejects_non_boolean_queue_state();
	puts("802.1x RADIUS retry timer allocation, queue-count, response-reschedule, identifier-reuse and clock-failure policy: PASS");
	return 0;
}
