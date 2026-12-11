#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "rc_notify_batch_policy.h"


static void
test_deferred_hotplug_event_retry_mapping(void)
{
	assert(rc_notify_hotplug_retry_flag("on_hotplug_usb_printer") == RC_NOTIFY_HOTPLUG_RETRY_PRINTER_PLUG);
	assert(rc_notify_hotplug_retry_flag("on_unplug_usb_printer") == RC_NOTIFY_HOTPLUG_RETRY_PRINTER_UNPLUG);
	assert(rc_notify_hotplug_retry_flag("on_hotplug_usb_modem") == RC_NOTIFY_HOTPLUG_RETRY_MODEM_PLUG);
	assert(rc_notify_hotplug_retry_flag("on_unplug_usb_modem") == RC_NOTIFY_HOTPLUG_RETRY_MODEM_UNPLUG);
	assert(rc_notify_hotplug_retry_flag("on_hotplug_mass_storage") == RC_NOTIFY_HOTPLUG_RETRY_STORAGE_PLUG);
	assert(rc_notify_hotplug_retry_flag("on_unplug_mass_storage") == RC_NOTIFY_HOTPLUG_RETRY_STORAGE_UNPLUG);
	assert(rc_notify_hotplug_retry_flag("restart_wan") == 0);
	assert(rc_notify_hotplug_retry_flag(NULL) == 0);
}

static void
test_deferred_hotplug_retry_lifecycle(void)
{
	unsigned int pending = 0;
	unsigned int printer, modem, storage_unplug;

	pending = rc_notify_hotplug_retry_record(
		pending, "on_hotplug_usb_printer", EIO);
	pending = rc_notify_hotplug_retry_record(
		pending, "on_unplug_usb_modem", -1);
	pending = rc_notify_hotplug_retry_record(
		pending, "on_unplug_mass_storage", EACCES);
	assert(pending == (RC_NOTIFY_HOTPLUG_RETRY_PRINTER_PLUG |
			   RC_NOTIFY_HOTPLUG_RETRY_MODEM_UNPLUG |
			   RC_NOTIFY_HOTPLUG_RETRY_STORAGE_UNPLUG));

	pending = rc_notify_hotplug_retry_record(
		pending, "on_hotplug_usb_printer", 0);
	assert(pending == (RC_NOTIFY_HOTPLUG_RETRY_PRINTER_PLUG |
			   RC_NOTIFY_HOTPLUG_RETRY_MODEM_UNPLUG |
			   RC_NOTIFY_HOTPLUG_RETRY_STORAGE_UNPLUG));

	printer = RC_NOTIFY_HOTPLUG_RETRY_PRINTER_PLUG;
	modem = RC_NOTIFY_HOTPLUG_RETRY_MODEM_UNPLUG;
	storage_unplug = RC_NOTIFY_HOTPLUG_RETRY_STORAGE_UNPLUG;
	assert(rc_notify_hotplug_retry_complete(pending, printer, 0) ==
	       (modem | storage_unplug));
	assert(rc_notify_hotplug_retry_complete(pending, storage_unplug, -1) == pending);
	assert(rc_notify_hotplug_retry_complete(pending, printer | modem | storage_unplug, 0) == 0);
}

static void
test_notification_directory_read_retry_lifecycle(void)
{
	rc_notify_read_retry_state_t state = { 0 };

	assert(RC_NOTIFY_READ_RETRY_DELAY_SECONDS == 5);
	assert(!rc_notify_read_retry_state_is_pending(&state));
	rc_notify_read_retry_state_record(&state, 0);
	assert(!rc_notify_read_retry_state_is_pending(&state));
	rc_notify_read_retry_state_record(&state, EIO);
	assert(rc_notify_read_retry_state_is_pending(&state));
	assert(rc_notify_read_retry_state_take(&state));
	assert(!rc_notify_read_retry_state_is_pending(&state));
	assert(!rc_notify_read_retry_state_take(&state));
	rc_notify_read_retry_state_record(&state, EACCES);
	assert(rc_notify_read_retry_state_is_pending(&state));
	rc_notify_read_retry_state_record(&state, 0);
	assert(rc_notify_read_retry_state_take(&state));
	assert(!rc_notify_read_retry_state_take(&state));
	rc_notify_read_retry_state_record(NULL, EIO);
	assert(!rc_notify_read_retry_state_is_pending(NULL));
	assert(!rc_notify_read_retry_state_take(NULL));
}

static void
test_batch_error_is_sticky_after_later_success(void)
{
	int result = 0;

	result = rc_notify_merge_action_result(result, EIO);
	result = rc_notify_merge_action_result(result, 0);
	result = rc_notify_merge_action_result(result, 0);
	assert(result == -1);
}


static unsigned int fake_alarm_remaining;
static unsigned int fake_alarm_calls;

static unsigned int
fake_alarm(unsigned int delay)
{
	unsigned int previous = fake_alarm_remaining;

	fake_alarm_remaining = delay;
	fake_alarm_calls++;
	return previous;
}

static void
test_shared_alarm_preserves_earliest_deadline(void)
{
	fake_alarm_remaining = 0;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(5U, fake_alarm);
	assert(fake_alarm_remaining == 5U && fake_alarm_calls == 1U);

	fake_alarm_remaining = 1U;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(5U, fake_alarm);
	assert(fake_alarm_remaining == 1U && fake_alarm_calls == 2U);

	fake_alarm_remaining = 4U;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(5U, fake_alarm);
	assert(fake_alarm_remaining == 4U && fake_alarm_calls == 2U);

	fake_alarm_remaining = 5U;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(5U, fake_alarm);
	assert(fake_alarm_remaining == 5U && fake_alarm_calls == 1U);

	fake_alarm_remaining = 10U;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(5U, fake_alarm);
	assert(fake_alarm_remaining == 5U && fake_alarm_calls == 1U);

	fake_alarm_remaining = 4U;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(1U, fake_alarm);
	assert(fake_alarm_remaining == 1U && fake_alarm_calls == 1U);

	fake_alarm_remaining = 2U;
	fake_alarm_calls = 0;
	rc_notify_alarm_schedule_earliest(0U, fake_alarm);
	assert(fake_alarm_remaining == 2U && fake_alarm_calls == 0U);
	rc_notify_alarm_schedule_earliest(5U, NULL);
	assert(fake_alarm_remaining == 2U && fake_alarm_calls == 0U);
}


int
main(void)
{
	assert(!rc_notify_batch_should_requeue(0, 1, 0));
	assert(!rc_notify_batch_should_requeue(9, 1, 0));
	assert(!rc_notify_batch_should_requeue(10, 0, 0));
	assert(rc_notify_batch_should_requeue(10, 1, 0));
	assert(rc_notify_batch_should_requeue(11, 1, 0));
	assert(!rc_notify_batch_should_requeue(10, 1, 1));
	assert(!rc_notify_batch_should_requeue(100, 1, 1));
	assert(rc_notify_merge_action_result(0, 0) == 0);
	assert(rc_notify_merge_action_result(0, EBUSY) == -1);
	assert(rc_notify_merge_action_result(0, EIO) == -1);
	assert(rc_notify_merge_action_result(0, 256) == -1);
	assert(rc_notify_merge_action_result(0, -1) == -1);
	assert(rc_notify_merge_action_result(-1, 0) == -1);
	assert(rc_notify_merge_action_result(-1, EBUSY) == -1);
	test_batch_error_is_sticky_after_later_success();
	test_notification_directory_read_retry_lifecycle();
	test_deferred_hotplug_event_retry_mapping();
	test_deferred_hotplug_retry_lifecycle();
	test_shared_alarm_preserves_earliest_deadline();

	return 0;
}
