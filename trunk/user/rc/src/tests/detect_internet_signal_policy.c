#include <stdio.h>
#include <errno.h>
#include "rc_integer_parse_policy.h"
#include "detect_internet_signal_policy.h"
#include "detect_internet_notification_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_timer_and_activity_are_deferred(void)
{
	volatile sig_atomic_t events = 0;
	volatile sig_atomic_t control = DI_CONTROL_NONE;
	volatile sig_atomic_t paused = 0;

	detect_internet_record_signal(&events, &control, &paused, SIGALRM);
	detect_internet_record_signal(&events, &control, &paused, SIGHUP);
	CHECK(events == (DI_PENDING_TIMER | DI_PENDING_ACTIVITY));
	CHECK(control == DI_CONTROL_NONE);
	CHECK(paused == 0);
	return 0;
}

static int
test_standard_signal_coalescing_is_bounded(void)
{
	volatile sig_atomic_t events = 0;
	volatile sig_atomic_t control = DI_CONTROL_NONE;
	volatile sig_atomic_t paused = 0;

	detect_internet_record_signal(&events, &control, &paused, SIGALRM);
	detect_internet_record_signal(&events, &control, &paused, SIGALRM);
	detect_internet_record_signal(&events, &control, &paused, SIGALRM);
	CHECK(events == DI_PENDING_TIMER);
	return 0;
}

static int
test_latest_control_request_wins(void)
{
	volatile sig_atomic_t events = 0;
	volatile sig_atomic_t control = DI_CONTROL_NONE;
	volatile sig_atomic_t paused = 0;

	detect_internet_record_signal(&events, &control, &paused, SIGUSR2);
	CHECK(control == DI_CONTROL_PAUSE);
	CHECK(paused == 1);
	detect_internet_record_signal(&events, &control, &paused, SIGUSR1);
	CHECK(control == DI_CONTROL_RESUME);
	/* Resume is applied in normal context, not from the signal handler. */
	CHECK(paused == 1);
	return 0;
}

static int
test_termination_is_fail_safe_and_sticky(void)
{
	volatile sig_atomic_t events = 0;
	volatile sig_atomic_t control = DI_CONTROL_NONE;
	volatile sig_atomic_t paused = 0;

	detect_internet_record_signal(&events, &control, &paused, SIGTERM);
	detect_internet_record_signal(&events, &control, &paused, SIGUSR1);
	CHECK(events == DI_PENDING_TERMINATE);
	CHECK(control == DI_CONTROL_RESUME);
	CHECK(paused == 1);
	return 0;
}

static int
test_notification_queue_failure_preserves_errno_or_falls_back(void)
{
	CHECK(detect_internet_notification_error(0, 0) == 0);
	CHECK(detect_internet_notification_error(-1, ENOSPC) == ENOSPC);
	CHECK(detect_internet_notification_error(-1, 0) == EIO);
	CHECK(detect_internet_notification_error(EACCES, 0) == EACCES);
	CHECK(detect_internet_notification_error(EIO, ENOSPC) == ENOSPC);
	return 0;
}

static int
test_failed_one_shot_action_uses_fast_retry_cadence(void)
{
	CHECK(detect_internet_notification_next_period(5UL, 0, 1) == 1UL);
	CHECK(detect_internet_notification_next_period(55UL, 0, 1) == 1UL);
	CHECK(detect_internet_notification_next_period(5UL, ENOSPC, 0) == 1UL);
	CHECK(detect_internet_notification_next_period(5UL, 0, 0) == 5UL);
	return 0;
}

static int
test_launcher_and_pidfile_errors_are_normalized(void)
{
	CHECK(detect_internet_operation_error(0, EPERM) == 0);
	CHECK(detect_internet_operation_error(-1, ESRCH) == ESRCH);
	CHECK(detect_internet_operation_error(-1, 0) == EIO);
	CHECK(detect_internet_operation_error(23, 0) == 23);
	CHECK(detect_internet_operation_error(-1, ENOSPC) == ENOSPC);
	return 0;
}

static int
test_pidfile_signal_retries_only_the_startup_publication_race(void)
{
	CHECK(!detect_internet_pidfile_signal_retry_required(0, ENOENT));
	CHECK(detect_internet_pidfile_signal_retry_required(-1, ENOENT));
	CHECK(detect_internet_pidfile_signal_retry_required(17, ENOENT));
	CHECK(!detect_internet_pidfile_signal_retry_required(-1, ESRCH));
	CHECK(!detect_internet_pidfile_signal_retry_required(-1, EACCES));
	CHECK(!detect_internet_pidfile_signal_retry_required(0, 0));
	return 0;
}

struct signal_retry_fixture {
	int signal_status[2];
	int signal_errno[2];
	int signal_calls;
	int wait_status;
	int wait_errno;
	int wait_calls;
	int expected_signal;
};

static int
mock_pidfile_signal(void *context, int signal_number)
{
	struct signal_retry_fixture *fixture =
		(struct signal_retry_fixture *)context;
	int index = fixture->signal_calls++;

	CHECK(index < 2);
	CHECK(signal_number == fixture->expected_signal);
	errno = fixture->signal_errno[index];
	return fixture->signal_status[index];
}

static int
mock_pidfile_ready_wait(void *context)
{
	struct signal_retry_fixture *fixture =
		(struct signal_retry_fixture *)context;

	fixture->wait_calls++;
	errno = fixture->wait_errno;
	return fixture->wait_status;
}

static int
test_signal_retries_only_after_pidfile_publication_wait(void)
{
	struct signal_retry_fixture fixture = {
		{ 0, 0 }, { 0, 0 }, 0, 0, 0, 0, SIGUSR1
	};

	errno = EBUSY;
	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, mock_pidfile_signal, mock_pidfile_ready_wait,
		&fixture) == 0);
	CHECK(fixture.signal_calls == 1 && fixture.wait_calls == 0);
	CHECK(errno == 0);

	fixture.signal_status[0] = -1;
	fixture.signal_errno[0] = EACCES;
	fixture.signal_calls = 0;
	fixture.wait_calls = 0;
	errno = EBUSY;
	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, mock_pidfile_signal, mock_pidfile_ready_wait,
		&fixture) == -1);
	CHECK(fixture.signal_calls == 1 && fixture.wait_calls == 0);
	CHECK(errno == EACCES);

	fixture.signal_status[0] = -1;
	fixture.signal_errno[0] = ENOENT;
	fixture.signal_status[1] = 0;
	fixture.signal_errno[1] = 0;
	fixture.signal_calls = 0;
	fixture.wait_status = 0;
	fixture.wait_errno = 0;
	fixture.wait_calls = 0;
	errno = EBUSY;
	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, mock_pidfile_signal, mock_pidfile_ready_wait,
		&fixture) == 0);
	CHECK(fixture.signal_calls == 2 && fixture.wait_calls == 1);
	CHECK(errno == 0);

	fixture.signal_calls = 0;
	fixture.wait_calls = 0;
	fixture.wait_status = ETIMEDOUT;
	fixture.wait_errno = ETIMEDOUT;
	errno = EBUSY;
	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, mock_pidfile_signal, mock_pidfile_ready_wait,
		&fixture) == ETIMEDOUT);
	CHECK(fixture.signal_calls == 1 && fixture.wait_calls == 1);
	CHECK(errno == ETIMEDOUT);

	fixture.signal_calls = 0;
	fixture.wait_calls = 0;
	fixture.wait_status = 0;
	fixture.wait_errno = 0;
	fixture.signal_status[1] = -1;
	fixture.signal_errno[1] = EPERM;
	errno = EBUSY;
	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, mock_pidfile_signal, mock_pidfile_ready_wait,
		&fixture) == -1);
	CHECK(fixture.signal_calls == 2 && fixture.wait_calls == 1);
	CHECK(errno == EPERM);

	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, NULL, mock_pidfile_ready_wait, &fixture) == EINVAL);
	CHECK(errno == EINVAL);
	CHECK(detect_internet_signal_with_readiness_retry(
		SIGUSR1, mock_pidfile_signal, NULL, &fixture) == EINVAL);
	CHECK(errno == EINVAL);
	return 0;
}

static int
test_pause_signal_failures_are_not_mistaken_for_confirmed_absence(void)
{
	CHECK(detect_internet_pause_error(0, EPERM) == 0);
	CHECK(detect_internet_pause_error(-1, ENOENT) == ENOENT);
	CHECK(detect_internet_pause_error(-1, ESRCH) == ESRCH);
	CHECK(detect_internet_pause_error(-1, EPERM) == EPERM);
	CHECK(detect_internet_pause_error(-1, 0) == EIO);
	CHECK(detect_internet_pause_error(37, 0) == 37);
	return 0;
}

static int
test_notification_result_restores_errno_after_logging(void)
{
	/* logmessage() may alter errno after the initiating operation failed. */
	errno = EBADF;
	CHECK(detect_internet_operation_result(ENOSPC) == ENOSPC);
	CHECK(errno == ENOSPC);

	/* Successful notifications do not make errno part of the API contract. */
	errno = EBUSY;
	CHECK(detect_internet_operation_result(0) == 0);
	CHECK(errno == EBUSY);
	return 0;
}

static int
test_resume_delay_store_failure_is_not_ignored(void)
{
	CHECK(detect_internet_operation_error(0, EACCES) == 0);
	CHECK(detect_internet_operation_error(-1, EACCES) == EACCES);
	CHECK(detect_internet_operation_error(-1, 0) == EIO);
	CHECK(detect_internet_operation_error(17, 0) == 17);
	return 0;
}

static int
test_resume_reset_failure_uses_fast_retry(void)
{
	/* Keep the retry cadence short until reset state reaches NVRAM. */
	CHECK(detect_internet_resume_delay_seconds(EIO, 60) == 1UL);
	CHECK(detect_internet_resume_delay_seconds(17, 120) == 1UL);

	/* Successful reset preserves the configured delay, clamped to one. */
	CHECK(detect_internet_resume_delay_seconds(0, 60) == 60UL);
	CHECK(detect_internet_resume_delay_seconds(0, 1) == 1UL);
	CHECK(detect_internet_resume_delay_seconds(0, 0) == 1UL);
	CHECK(detect_internet_resume_delay_seconds(0, -5) == 1UL);
	return 0;
}

static int
test_unknown_signals_and_invalid_arguments_are_ignored(void)
{
	volatile sig_atomic_t events = 0;
	volatile sig_atomic_t control = DI_CONTROL_NONE;
	volatile sig_atomic_t paused = 0;

	detect_internet_record_signal(&events, &control, &paused, SIGCHLD);
	detect_internet_record_signal(NULL, &control, &paused, SIGALRM);
	detect_internet_record_signal(&events, NULL, &paused, SIGUSR1);
	detect_internet_record_signal(&events, &control, NULL, SIGUSR2);
	CHECK(events == 0);
	CHECK(control == DI_CONTROL_NONE);
	CHECK(paused == 0);
	return 0;
}

static int
test_alarm_timer_failure_is_normalized(void)
{
	CHECK(detect_internet_alarm_timer_status(0, EACCES) == 0);
	CHECK(detect_internet_alarm_timer_status(-1, EINVAL) == EINVAL);
	CHECK(detect_internet_alarm_timer_status(-1, 0) == EIO);
	CHECK(detect_internet_alarm_timer_status(1, EIO) == EIO);
	return 0;
}

static int
test_startup_timer_is_required_only_for_active_retry_work(void)
{
	CHECK(detect_internet_initial_timer_seconds(0, 0, 0, 1) == 0UL);
	CHECK(detect_internet_initial_timer_seconds(5, 0, 0, 0) == 5UL);
	CHECK(detect_internet_initial_timer_seconds(0, EIO, 0, 1) == 1UL);
	CHECK(detect_internet_initial_timer_seconds(0, 0, EIO, 1) == 1UL);
	CHECK(detect_internet_initial_timer_seconds(5, EIO, EACCES, 0) == 1UL);
	CHECK(detect_internet_initial_timer_seconds(5, 0, EIO, 0) == 5UL);
	return 0;
}


static int
test_autorun_integer_overflow_is_rejected(void)
{
	int value = 23;

	errno = 0;
	CHECK(rc_atoi_checked("60", &value) == 0 && value == 60);

	value = 23;
	errno = 0;
	CHECK(rc_atoi_checked("2147483648", &value) == -1);
	CHECK(errno == ERANGE && value == 23);

	errno = 0;
	CHECK(rc_atoi_checked("-2147483649", &value) == -1);
	CHECK(errno == ERANGE && value == 23);
	return 0;
}

int
main(void)
{
	CHECK(test_timer_and_activity_are_deferred() == 0);
	CHECK(test_standard_signal_coalescing_is_bounded() == 0);
	CHECK(test_latest_control_request_wins() == 0);
	CHECK(test_termination_is_fail_safe_and_sticky() == 0);
	CHECK(test_notification_queue_failure_preserves_errno_or_falls_back() == 0);
	CHECK(test_failed_one_shot_action_uses_fast_retry_cadence() == 0);
	CHECK(test_launcher_and_pidfile_errors_are_normalized() == 0);
	CHECK(test_pidfile_signal_retries_only_the_startup_publication_race() == 0);
	CHECK(test_signal_retries_only_after_pidfile_publication_wait() == 0);
	CHECK(test_pause_signal_failures_are_not_mistaken_for_confirmed_absence() == 0);
	CHECK(test_notification_result_restores_errno_after_logging() == 0);
	CHECK(test_resume_delay_store_failure_is_not_ignored() == 0);
	CHECK(test_resume_reset_failure_uses_fast_retry() == 0);
	CHECK(test_unknown_signals_and_invalid_arguments_are_ignored() == 0);
	CHECK(test_alarm_timer_failure_is_normalized() == 0);
	CHECK(test_startup_timer_is_required_only_for_active_retry_work() == 0);
	CHECK(test_autorun_integer_overflow_is_rejected() == 0);
	puts("detect_internet signal deferral and timer readiness policy: PASS");
	return 0;
}
