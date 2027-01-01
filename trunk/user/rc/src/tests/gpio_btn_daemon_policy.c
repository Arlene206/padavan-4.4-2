#include <errno.h>
#include <stdio.h>

#include "gpio_btn_daemon_policy.h"
#include "service_start_status.h"
#include "gpio_btn_signal_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_running_daemon_satisfies_start(void)
{
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_RUNNING) == 0);
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_RUNNING) == 0);
	return 0;
}

static int
test_missing_daemon_fails_start(void)
{
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_ABSENT) == ESRCH);
	return 0;
}

static int
test_ready_lock_is_required_for_a_running_daemon(void)
{
	CHECK(gpio_btn_start_readiness_status(0, PROCESS_PRESENCE_RUNNING, 0) == EAGAIN);
	CHECK(gpio_btn_start_readiness_status(0, PROCESS_PRESENCE_RUNNING, 1) == 0);
	CHECK(gpio_btn_start_readiness_status(0, PROCESS_PRESENCE_ABSENT, 0) == ESRCH);
	CHECK(gpio_btn_start_readiness_status(0, PROCESS_PRESENCE_ABSENT, 1) == 0);
	CHECK(gpio_btn_start_readiness_status(0, PROCESS_PRESENCE_UNKNOWN, 1) == EIO);
	CHECK(gpio_btn_start_readiness_status(0, PROCESS_PRESENCE_RUNNING, 2) == EINVAL);
	CHECK(gpio_btn_start_readiness_status(EBUSY, PROCESS_PRESENCE_RUNNING, 0) == EBUSY);
	return 0;
}

static int
test_unknown_inventory_fails_closed(void)
{
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_UNKNOWN) == EIO);
	CHECK(gpio_btn_start_policy_status(0, (enum process_presence)99) == EIO);
	return 0;
}

static int
test_only_proc_identity_eagain_is_retryable_during_startup(void)
{
	CHECK(gpio_btn_start_scan_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, EAGAIN));
	CHECK(!gpio_btn_start_scan_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, EIO));
	CHECK(!gpio_btn_start_scan_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, EACCES));
	CHECK(!gpio_btn_start_scan_retryable_unknown(
		PROCESS_PRESENCE_UNKNOWN, 0));
	CHECK(!gpio_btn_start_scan_retryable_unknown(
		PROCESS_PRESENCE_ABSENT, EAGAIN));
	CHECK(!gpio_btn_start_scan_retryable_unknown(
		PROCESS_PRESENCE_RUNNING, EAGAIN));
	CHECK(!gpio_btn_start_scan_retryable_unknown(
		(enum process_presence)99, EAGAIN));
	return 0;
}

static int
test_preflight_retries_only_eagain_with_bounded_budget(void)
{
	int retry = -1;
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_UNKNOWN, EAGAIN, 0U, 4U, &retry) == EAGAIN);
	CHECK(retry == 1);
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_UNKNOWN, EAGAIN, 2U, 4U, &retry) == EAGAIN);
	CHECK(retry == 1);
	retry = -1;
	errno = 0;
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_UNKNOWN, EAGAIN, 3U, 4U, &retry) == ETIMEDOUT);
	CHECK(retry == 0 && errno == ETIMEDOUT);
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_UNKNOWN, EACCES, 0U, 4U, &retry) == EACCES);
	CHECK(retry == 0 && errno == EACCES);
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_ABSENT, EAGAIN, 0U, 4U, &retry) == 0);
	CHECK(retry == 0);
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_RUNNING, 0, 0U, 4U, &retry) == 0);
	CHECK(retry == 0);
	errno = 0;
	CHECK(gpio_btn_start_preflight_scan_status(
		(enum process_presence)99, EAGAIN, 0U, 4U, &retry) == EIO);
	CHECK(retry == 0 && errno == EIO);
	errno = 0;
	CHECK(gpio_btn_start_preflight_scan_status(
		PROCESS_PRESENCE_UNKNOWN, EAGAIN, 0U, 0U, &retry) == EINVAL);
	CHECK(errno == EINVAL);
	return 0;
}

static int
test_launcher_error_is_preserved(void)
{
	CHECK(gpio_btn_start_policy_status(EIO, PROCESS_PRESENCE_UNKNOWN) == EIO);
	CHECK(gpio_btn_start_policy_status(EBUSY, PROCESS_PRESENCE_RUNNING) == EBUSY);
	CHECK(gpio_btn_start_policy_status(-1, PROCESS_PRESENCE_ABSENT) == -1);
	return 0;
}

static int
test_negative_launcher_failure_uses_saved_errno(void)
{
	CHECK(gpio_btn_start_failure_status(0, EACCES) == 0);
	CHECK(gpio_btn_start_failure_status(EIO, ENOENT) == EIO);
	CHECK(gpio_btn_start_failure_status(-1, ENOENT) == ENOENT);
	CHECK(gpio_btn_start_failure_status(-1, EAGAIN) == EAGAIN);
	CHECK(gpio_btn_start_failure_status(-1, 0) == EIO);
	return 0;
}

static int
test_eval_launcher_exit_status_is_not_errno(void)
{
	CHECK(rc_service_eval_failure_errno(0, EACCES) == 0);
	CHECK(rc_service_eval_failure_errno(1, 0) == EIO);
	CHECK(rc_service_eval_failure_errno(17, 0) == EIO);
	CHECK(rc_service_eval_failure_errno(127, 0) == EIO);
	CHECK(rc_service_eval_failure_errno(255, 0) == EIO);
	CHECK(rc_service_eval_failure_errno(-1, ENOENT) == ENOENT);
	return 0;
}

struct startup_wait_fixture {
	int result;
	int error;
	unsigned int calls;
	unsigned int seconds;
};

static int
fixture_startup_wait(void *context, unsigned int seconds)
{
	struct startup_wait_fixture *fixture =
		(struct startup_wait_fixture *)context;

	fixture->calls++;
	fixture->seconds = seconds;
	if (fixture->error != 0)
		errno = fixture->error;
	return fixture->result;
}

static int
test_startup_wait_status_preserves_interruption(void)
{
	struct startup_wait_fixture fixture;

	fixture.result = 0;
	fixture.error = 0;
	fixture.calls = 0;
	fixture.seconds = 0;
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 1U) == 0);
	CHECK(fixture.calls == 1U && fixture.seconds == 1U);

	fixture.result = -1;
	fixture.error = EINTR;
	fixture.calls = 0;
	errno = 0;
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 1U) == EINTR);
	CHECK(fixture.calls == 1U);

	fixture.result = -1;
	fixture.error = 0;
	fixture.calls = 0;
	errno = EINTR;
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 1U) == EIO);
	CHECK(fixture.calls == 1U);

	errno = 0;
	CHECK(gpio_btn_start_wait_status_with(NULL, &fixture, 1U) == EINVAL);
	CHECK(errno == EINVAL);
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 0U) == EINVAL);
	CHECK(errno == EINVAL);
	return 0;
}

struct gpio_btn_signal_setup_fixture {
	int fail_step;
	int fail_error;
	unsigned int calls[GPIO_BTN_SIGNAL_SETUP_STEP_COUNT];
};

static int
gpio_btn_signal_setup_operation(
	void *context, enum gpio_btn_signal_setup_step step)
{
	struct gpio_btn_signal_setup_fixture *fixture =
		(struct gpio_btn_signal_setup_fixture *)context;

	if (!fixture || step < GPIO_BTN_SIGNAL_SETUP_MASK ||
	    step >= GPIO_BTN_SIGNAL_SETUP_STEP_COUNT) {
		errno = EINVAL;
		return -1;
	}
	fixture->calls[step]++;
	if (fixture->fail_step == (int)step) {
		errno = fixture->fail_error;
		return -1;
	}
	return 0;
}

static int
test_signal_setup_runs_all_required_operations(void)
{
	struct gpio_btn_signal_setup_fixture fixture;
	int step;

	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_step = -1;
	CHECK(gpio_btn_signal_setup_status_with(
		gpio_btn_signal_setup_operation, &fixture) == 0);
	for (step = GPIO_BTN_SIGNAL_SETUP_MASK;
	     step < GPIO_BTN_SIGNAL_SETUP_STEP_COUNT; step++)
		CHECK(fixture.calls[step] == 1U);
	return 0;
}

static int
test_signal_setup_failure_stops_before_daemonization(void)
{
	struct gpio_btn_signal_setup_fixture fixture;
	static const int errors[GPIO_BTN_SIGNAL_SETUP_STEP_COUNT] = {
		EINVAL, EPERM, EIO
	};
	int step, prior, status;

	for (step = GPIO_BTN_SIGNAL_SETUP_MASK;
	     step < GPIO_BTN_SIGNAL_SETUP_STEP_COUNT; step++) {
		memset(&fixture, 0, sizeof(fixture));
		fixture.fail_step = step;
		fixture.fail_error = errors[step];
		errno = 0;
		status = gpio_btn_signal_setup_status_with(
			gpio_btn_signal_setup_operation, &fixture);
		CHECK(status == errors[step]);
		CHECK(errno == errors[step]);
		for (prior = GPIO_BTN_SIGNAL_SETUP_MASK;
		     prior < GPIO_BTN_SIGNAL_SETUP_STEP_COUNT; prior++) {
			if (prior <= step)
				CHECK(fixture.calls[prior] == 1U);
			else
				CHECK(fixture.calls[prior] == 0U);
		}
	}
	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_step = GPIO_BTN_SIGNAL_SETUP_TERM;
	fixture.fail_error = 0;
	errno = 0;
	CHECK(gpio_btn_signal_setup_status_with(
		gpio_btn_signal_setup_operation, &fixture) == EIO);
	CHECK(errno == EIO);
	CHECK(gpio_btn_signal_setup_status_with(NULL, &fixture) == EINVAL);
	CHECK(errno == EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_running_daemon_satisfies_start() == 0);
	CHECK(test_missing_daemon_fails_start() == 0);
	CHECK(test_ready_lock_is_required_for_a_running_daemon() == 0);
	CHECK(test_launcher_error_is_preserved() == 0);
	CHECK(test_negative_launcher_failure_uses_saved_errno() == 0);
	CHECK(test_eval_launcher_exit_status_is_not_errno() == 0);
	CHECK(test_unknown_inventory_fails_closed() == 0);
	CHECK(test_only_proc_identity_eagain_is_retryable_during_startup() == 0);
	CHECK(test_preflight_retries_only_eagain_with_bounded_budget() == 0);
	CHECK(test_startup_wait_status_preserves_interruption() == 0);
	CHECK(test_signal_setup_runs_all_required_operations() == 0);
	CHECK(test_signal_setup_failure_stops_before_daemonization() == 0);
	puts("GPIO button daemon startup and signal setup fail-closed policies: PASS");
	return 0;
}
