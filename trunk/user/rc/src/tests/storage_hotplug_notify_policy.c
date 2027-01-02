#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "storage_hotplug_notify_policy.h"

static void
test_success_requires_both_operation_and_notification(void)
{
	assert(storage_hotplug_completion_status(0, 0) == 0);
	assert(storage_hotplug_completion_status(1, 0) == 1);
	assert(storage_hotplug_completion_status(-1, 0) == 1);
	assert(storage_hotplug_completion_status(0, -1) == 1);
	assert(storage_hotplug_completion_status(0, 2) == 1);
	assert(storage_hotplug_completion_status(1, -1) == 1);
}

static void
test_notification_errors_never_become_success(void)
{
	assert(storage_hotplug_completion_status(0, -EIO) == 1);
	assert(storage_hotplug_completion_status(0, -EACCES) == 1);
}


typedef struct {
	int notify_status;
	int retry_status;
	int notify_calls;
	int retry_calls;
	const char *last_event;
} notify_mock_t;

static int
mock_notify_once(const char *event_name, void *context)
{
	notify_mock_t *mock = (notify_mock_t *)context;

	mock->notify_calls++;
	mock->last_event = event_name;
	return mock->notify_status;
}

static int
mock_schedule_retry(const char *event_name, void *context)
{
	notify_mock_t *mock = (notify_mock_t *)context;

	mock->retry_calls++;
	mock->last_event = event_name;
	return mock->retry_status;
}

static void
test_initial_queue_success_does_not_retry(void)
{
	notify_mock_t mock = { 0, -EIO, 0, 0, NULL };
	storage_hotplug_notification_result_t result = { 0, 0, 0 };

	assert(storage_hotplug_notify_with_retry(
		"on_hotplug_mass_storage", mock_notify_once,
		mock_schedule_retry, &mock, &result) == 0);
	assert(mock.notify_calls == 1);
	assert(mock.retry_calls == 0);
	assert(result.initial_status == 0);
	assert(result.retry_attempted == 0);
	assert(result.retry_status == 0);
	assert(strcmp(mock.last_event, "on_hotplug_mass_storage") == 0);
}

static void
test_transient_queue_failure_is_retried_once(void)
{
	notify_mock_t mock = { -EIO, 0, 0, 0, NULL };
	storage_hotplug_notification_result_t result = { 0, 0, 0 };

	assert(storage_hotplug_notify_with_retry(
		"on_unplug_mass_storage", mock_notify_once,
		mock_schedule_retry, &mock, &result) == 0);
	assert(mock.notify_calls == 1);
	assert(mock.retry_calls == 1);
	assert(result.initial_status == -EIO);
	assert(result.retry_attempted == 1);
	assert(result.retry_status == 0);
	assert(strcmp(mock.last_event, "on_unplug_mass_storage") == 0);
}

static void
test_usb_printer_and_modem_events_retry_failed_queue_once(void)
{
	static const char *const event_names[] = {
		"on_hotplug_usb_printer",
		"on_unplug_usb_printer",
		"on_hotplug_usb_modem",
		"on_unplug_usb_modem",
		NULL
	};
	unsigned int i;

	for (i = 0; event_names[i] != NULL; ++i) {
		notify_mock_t mock = { -EIO, 0, 0, 0, NULL };
		storage_hotplug_notification_result_t result = { 0, 0, 0 };

		assert(storage_hotplug_notify_with_retry(
			event_names[i], mock_notify_once,
			mock_schedule_retry, &mock, &result) == 0);
		assert(mock.notify_calls == 1);
		assert(mock.retry_calls == 1);
		assert(result.initial_status == -EIO);
		assert(result.retry_attempted == 1);
		assert(result.retry_status == 0);
		assert(strcmp(mock.last_event, event_names[i]) == 0);
	}
}


static void
test_retry_failure_is_reported(void)
{
	notify_mock_t mock = { -EIO, -EACCES, 0, 0, NULL };
	storage_hotplug_notification_result_t result = { 0, 0, 0 };
	int status;

	status = storage_hotplug_notify_with_retry(
		"on_hotplug_mass_storage", mock_notify_once,
		mock_schedule_retry, &mock, &result);
	assert(status == -EACCES);
	assert(storage_hotplug_completion_status(0, status) == 1);
	assert(mock.notify_calls == 1);
	assert(mock.retry_calls == 1);
	assert(result.initial_status == -EIO);
	assert(result.retry_attempted == 1);
	assert(result.retry_status == -EACCES);
}

static void
test_failed_restore_does_not_queue_storage_start_event(void)
{
	notify_mock_t mock = { 0, 0, 0, 0, NULL };

	errno = EBUSY;
	assert(storage_hotplug_notify_after_restore(
		-1, "on_hotplug_mass_storage", mock_notify_once, &mock) == -1);
	assert(errno == EBUSY);
	assert(mock.notify_calls == 0);
	assert(mock.retry_calls == 0);
}

static void
test_successful_restore_queues_storage_start_event_without_add(void)
{
	notify_mock_t mock = { 0, 0, 0, 0, NULL };

	errno = 0;
	assert(storage_hotplug_notify_after_restore(
		0, "on_hotplug_mass_storage", mock_notify_once, &mock) == 0);
	assert(mock.notify_calls == 1);
	assert(mock.retry_calls == 0);
	assert(strcmp(mock.last_event, "on_hotplug_mass_storage") == 0);
}

static void
test_retry_rejects_invalid_inputs(void)
{
	notify_mock_t mock = { -EIO, 0, 0, 0, NULL };
	storage_hotplug_notification_result_t result = { 0, 0, 0 };

	assert(storage_hotplug_notify_with_retry(
		NULL, mock_notify_once, mock_schedule_retry, &mock, &result) == EINVAL);
	assert(storage_hotplug_notify_with_retry(
		"event", NULL, mock_schedule_retry, &mock, &result) == EINVAL);
	assert(storage_hotplug_notify_with_retry(
		"event", mock_notify_once, NULL, &mock, &result) == EINVAL);
	assert(storage_hotplug_notify_with_retry(
		"event", mock_notify_once, mock_schedule_retry, &mock, NULL) == EINVAL);
	assert(mock.notify_calls == 0);
	assert(mock.retry_calls == 0);
}

int
main(void)
{
	test_success_requires_both_operation_and_notification();
	test_notification_errors_never_become_success();
	test_initial_queue_success_does_not_retry();
	test_transient_queue_failure_is_retried_once();
	test_usb_printer_and_modem_events_retry_failed_queue_once();
	test_retry_failure_is_reported();
	test_failed_restore_does_not_queue_storage_start_event();
	test_successful_restore_queues_storage_start_event_without_add();
	test_retry_rejects_invalid_inputs();
	puts("storage hotplug notification status policy: PASS");
	return 0;
}
