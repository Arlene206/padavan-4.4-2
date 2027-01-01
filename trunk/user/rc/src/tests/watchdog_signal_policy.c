#include <errno.h>
#include <stdio.h>

#include "watchdog_signal_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_signal_events_are_recorded(void)
{
	volatile sig_atomic_t events = 0;

	watchdog_record_signal(&events, SIGALRM);
	watchdog_record_signal(&events, SIGHUP);
	watchdog_record_signal(&events, SIGUSR1);
	watchdog_record_signal(&events, SIGUSR2);
	watchdog_record_signal(&events, SIGTERM);
	CHECK(events == (WD_PENDING_TIMER | WD_PENDING_TIME_REFRESH |
			 WD_PENDING_WIFI2_STATE | WD_PENDING_WIFI5_STATE |
			 WD_PENDING_TERMINATE));
	return 0;
}

static int
test_repeated_standard_signals_coalesce(void)
{
	volatile sig_atomic_t events = 0;
	int i;

	for (i = 0; i < 8; i++) {
		watchdog_record_signal(&events, SIGALRM);
		watchdog_record_signal(&events, SIGHUP);
		watchdog_record_signal(&events, SIGUSR1);
		watchdog_record_signal(&events, SIGUSR2);
	}
	CHECK(events == (WD_PENDING_TIMER | WD_PENDING_TIME_REFRESH |
			 WD_PENDING_WIFI2_STATE | WD_PENDING_WIFI5_STATE));
	return 0;
}

static int
test_termination_is_sticky_and_coexists_with_work(void)
{
	volatile sig_atomic_t events = 0;

	watchdog_record_signal(&events, SIGTERM);
	watchdog_record_signal(&events, SIGALRM);
	watchdog_record_signal(&events, SIGUSR1);
	watchdog_record_signal(&events, SIGUSR2);
	watchdog_record_signal(&events, SIGHUP);
	CHECK(events & WD_PENDING_TERMINATE);
	CHECK(events == (WD_PENDING_TERMINATE | WD_PENDING_TIMER |
			 WD_PENDING_TIME_REFRESH | WD_PENDING_WIFI2_STATE |
			 WD_PENDING_WIFI5_STATE));
	return 0;
}

static int
test_snapshot_clears_only_the_consumed_batch(void)
{
	volatile sig_atomic_t events = 0;
	sig_atomic_t snapshot;

	watchdog_record_signal(&events, SIGHUP);
	watchdog_record_signal(&events, SIGUSR1);
	watchdog_record_signal(&events, SIGUSR2);
	snapshot = watchdog_take_pending_events(&events);
	CHECK(snapshot == (WD_PENDING_TIME_REFRESH | WD_PENDING_WIFI2_STATE |
			   WD_PENDING_WIFI5_STATE));
	CHECK(events == 0);

	watchdog_record_signal(&events, SIGALRM);
	CHECK(watchdog_take_pending_events(&events) == WD_PENDING_TIMER);
	CHECK(events == 0);
	return 0;
}

static int
test_pending_termination_suppresses_remaining_batch_work(void)
{
	volatile sig_atomic_t pending = 0;
	sig_atomic_t batch = WD_PENDING_TIME_REFRESH |
		WD_PENDING_WIFI2_STATE | WD_PENDING_WIFI5_STATE | WD_PENDING_TIMER;

	CHECK(watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_TIME_REFRESH));
	CHECK(watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_WIFI2_STATE));
	CHECK(watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_WIFI5_STATE));
	CHECK(watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_TIMER));
	watchdog_record_signal(&pending, SIGTERM);
	CHECK(!watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_TIME_REFRESH));
	CHECK(!watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_WIFI2_STATE));
	CHECK(!watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_WIFI5_STATE));
	CHECK(!watchdog_should_dispatch_pending_event(
		&pending, batch, WD_PENDING_TIMER));
	CHECK(!watchdog_should_dispatch_pending_event(NULL, batch, WD_PENDING_TIMER));
	CHECK(!watchdog_should_dispatch_pending_event(&pending, batch, 0));
	CHECK(!watchdog_should_dispatch_pending_event(
		&pending, WD_PENDING_TIMER, WD_PENDING_WIFI2_STATE));
	return 0;
}

static int
test_unmanaged_signals_and_null_state_are_ignored(void)
{
	volatile sig_atomic_t events = 0;

	watchdog_record_signal(&events, SIGCHLD);
	watchdog_record_signal(NULL, SIGTERM);
	CHECK(events == 0);
	CHECK(watchdog_take_pending_events(NULL) == 0);
	return 0;
}

static int
test_scheduled_state_commits_only_after_pid1_accepts_notification(void)
{
	CHECK(watchdog_notification_state_commit(-1, 1, 0) == 1);
	CHECK(watchdog_notification_state_commit(-1, 1, -1) == -1);
	CHECK(watchdog_notification_state_commit(-1, 0, EACCES) == -1);
	CHECK(watchdog_notification_state_commit(1, 0, 0) == 0);
	CHECK(watchdog_notification_state_commit(1, 0, -1) == 1);
	CHECK(watchdog_notification_state_commit(0, 1, EIO) == 0);
	return 0;
}

static int
test_wifi_band_signals_are_independent(void)
{
	volatile sig_atomic_t events = 0;

	watchdog_record_signal(&events, SIGUSR1);
	watchdog_record_signal(&events, SIGUSR2);
	watchdog_record_signal(&events, SIGUSR1);
	CHECK(events == (WD_PENDING_WIFI2_STATE | WD_PENDING_WIFI5_STATE));
	CHECK(watchdog_wifi_signal_number(0) == SIGUSR1);
	CHECK(watchdog_wifi_signal_number(1) == SIGUSR2);
	CHECK(watchdog_wifi_signal_number(-1) == 0);
	CHECK(watchdog_wifi_signal_number(2) == 0);
	return 0;
}

static int
test_wifi_notification_restarts_missing_watchdog_and_retries_signal(void)
{
	CHECK(watchdog_wifi_notification_error(0, EIO, -1, EIO, -1, EIO) == 0);
	CHECK(watchdog_wifi_notification_error(-1, ENOENT, 0, 0, 0, 0) == 0);
	CHECK(watchdog_wifi_notification_error(-1, ESRCH, 0, 0, 0, EIO) == 0);
	CHECK(watchdog_wifi_notification_error(-1, ENOENT, 0, 0, -1, EPERM) == EPERM);
	CHECK(watchdog_wifi_notification_error(-1, ESRCH, -1, EBUSY, 0, 0) == EBUSY);
	CHECK(watchdog_wifi_notification_error(-1, ENOENT, 7, 0, 0, 0) == 7);
	CHECK(watchdog_wifi_notification_error(-1, EPERM, 0, 0, 0, 0) == EPERM);
	CHECK(watchdog_wifi_notification_error(-1, 0, 0, 0, 0, 0) == EIO);
	CHECK(watchdog_wifi_notification_error(-1, ENOENT, -1, 0, 0, 0) == EIO);
	CHECK(watchdog_wifi_notification_error(-1, ENOENT, 0, 0, -1, 0) == EIO);
	CHECK(watchdog_wifi_notification_error(5, 0, 0, 0, 0, 0) == 5);
	return 0;
}

static int
test_manual_toggle_notification_fails_closed_only_for_radio_on(void)
{
	CHECK(watchdog_wifi_toggle_notification_error(1, 0) == 0);
	CHECK(watchdog_wifi_toggle_notification_error(1, EIO) == EIO);
	CHECK(watchdog_wifi_toggle_notification_error(1, -1) == EIO);
	CHECK(watchdog_wifi_toggle_notification_error(0, 0) == 0);
	CHECK(watchdog_wifi_toggle_notification_error(0, ENOENT) == 0);
	CHECK(watchdog_wifi_toggle_notification_error(0, -1) == 0);
	CHECK(watchdog_wifi_toggle_notification_error(-1, 0) == EINVAL);
	CHECK(watchdog_wifi_toggle_notification_error(2, EIO) == EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_signal_events_are_recorded() == 0);
	CHECK(test_repeated_standard_signals_coalesce() == 0);
	CHECK(test_termination_is_sticky_and_coexists_with_work() == 0);
	CHECK(test_snapshot_clears_only_the_consumed_batch() == 0);
	CHECK(test_pending_termination_suppresses_remaining_batch_work() == 0);
	CHECK(test_unmanaged_signals_and_null_state_are_ignored() == 0);
	CHECK(test_scheduled_state_commits_only_after_pid1_accepts_notification() == 0);
	CHECK(test_wifi_band_signals_are_independent() == 0);
	CHECK(test_wifi_notification_restarts_missing_watchdog_and_retries_signal() == 0);
	CHECK(test_manual_toggle_notification_fails_closed_only_for_radio_on() == 0);
	puts("watchdog signal and schedule notification policy: PASS");
	return 0;
}
