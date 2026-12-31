#include <stdio.h>
#include <errno.h>
#include <signal.h>

#include "detect_link_notification_policy.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int
test_success_ignores_stale_errno(void)
{
    CHECK(detect_link_notification_status(0, EACCES) == 0);
    return 0;
}

static int
test_positive_launcher_status_is_preserved(void)
{
    CHECK(detect_link_notification_status(17, EACCES) == 17);
    return 0;
}

static int
test_signal_failure_preserves_errno(void)
{
    CHECK(detect_link_notification_status(-1, ESRCH) == ESRCH);
    return 0;
}

static int
test_errno_less_failure_is_not_reported_as_success(void)
{
    CHECK(detect_link_notification_status(-1, 0) == EIO);
    return 0;
}

struct led_refresh_result {
    int calls;
    int status;
};

static int
report_led_refresh_result(void *context)
{
    struct led_refresh_result *result =
        (struct led_refresh_result *)context;

    result->calls++;
    return result->status;
}

static int
test_failed_front_led_publication_skips_stale_refresh(void)
{
    struct led_refresh_result result = { 0, 0 };

    CHECK(detect_link_led_publish_status(
        EACCES, report_led_refresh_result, &result) == EACCES);
    CHECK(result.calls == 0);
    return 0;
}

static int
test_successful_front_led_publication_refreshes_once(void)
{
    struct led_refresh_result result = { 0, 0 };

    CHECK(detect_link_led_publish_status(
        0, report_led_refresh_result, &result) == 0);
    CHECK(result.calls == 1);
    return 0;
}

static int
test_switch_led_refresh_failure_is_reported(void)
{
    struct led_refresh_result result = { 0, EIO };

    CHECK(detect_link_led_publish_status(
        0, report_led_refresh_result, &result) == EIO);
    CHECK(result.calls == 1);
    return 0;
}

static int
test_negative_switch_led_refresh_failure_is_preserved(void)
{
    struct led_refresh_result result = { 0, -1 };

    CHECK(detect_link_led_publish_status(
        0, report_led_refresh_result, &result) == -1);
    CHECK(result.calls == 1);
    return 0;
}

static int
test_negative_front_led_write_failure_is_preserved(void)
{
    struct led_refresh_result result = { 0, -1 };

    CHECK(detect_link_led_publish_status(
        -1, report_led_refresh_result, &result) == -1);
    CHECK(result.calls == 0);
    return 0;
}

static int
test_missing_front_led_refresh_callback_fails_closed(void)
{
    CHECK(detect_link_led_publish_status(0, NULL, NULL) == EINVAL);
    return 0;
}


struct readiness_retry_fixture {
	int signal_status[2];
	int signal_errno[2];
	int signal_calls;
	int wait_status;
	int wait_errno;
	int wait_calls;
	int expected_signal;
	int unexpected_call;
};

static int
mock_readiness_retry_signal(void *context, int signal_number)
{
	struct readiness_retry_fixture *fixture =
		(struct readiness_retry_fixture *)context;
	int index = fixture->signal_calls++;

	if (index >= 2 || signal_number != fixture->expected_signal) {
		fixture->unexpected_call = 1;
		errno = EINVAL;
		return -1;
	}
	errno = fixture->signal_errno[index];
	return fixture->signal_status[index];
}

static int
mock_readiness_retry_wait(void *context)
{
	struct readiness_retry_fixture *fixture =
		(struct readiness_retry_fixture *)context;

	fixture->wait_calls++;
	errno = fixture->wait_errno;
	return fixture->wait_status;
}

static int
test_pidfile_signal_retries_only_enoent_after_readiness_wait(void)
{
	struct readiness_retry_fixture fixture = {
		{ 0, 0 }, { 0, 0 }, 0, 0, 0, 0, SIGHUP, 0
	};

	errno = EBUSY;
	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, mock_readiness_retry_signal, mock_readiness_retry_wait,
		&fixture) == 0);
	CHECK(fixture.signal_calls == 1 && fixture.wait_calls == 0);
	CHECK(!fixture.unexpected_call && errno == 0);

	fixture.signal_status[0] = -1;
	fixture.signal_errno[0] = EACCES;
	fixture.signal_calls = 0;
	fixture.wait_calls = 0;
	errno = EBUSY;
	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, mock_readiness_retry_signal, mock_readiness_retry_wait,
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
	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, mock_readiness_retry_signal, mock_readiness_retry_wait,
		&fixture) == 0);
	CHECK(fixture.signal_calls == 2 && fixture.wait_calls == 1);
	CHECK(!fixture.unexpected_call && errno == 0);

	fixture.signal_calls = 0;
	fixture.wait_calls = 0;
	fixture.wait_status = ETIMEDOUT;
	fixture.wait_errno = ETIMEDOUT;
	errno = EBUSY;
	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, mock_readiness_retry_signal, mock_readiness_retry_wait,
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
	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, mock_readiness_retry_signal, mock_readiness_retry_wait,
		&fixture) == -1);
	CHECK(fixture.signal_calls == 2 && fixture.wait_calls == 1);
	CHECK(errno == EPERM && !fixture.unexpected_call);

	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, NULL, mock_readiness_retry_wait, &fixture) == EINVAL);
	CHECK(errno == EINVAL);
	CHECK(detect_link_signal_with_readiness_retry(
		SIGHUP, mock_readiness_retry_signal, NULL, &fixture) == EINVAL);
	CHECK(errno == EINVAL);
	return 0;
}

int
main(void)
{
    CHECK(test_success_ignores_stale_errno() == 0);
    CHECK(test_positive_launcher_status_is_preserved() == 0);
    CHECK(test_signal_failure_preserves_errno() == 0);
    CHECK(test_errno_less_failure_is_not_reported_as_success() == 0);
    CHECK(test_failed_front_led_publication_skips_stale_refresh() == 0);
    CHECK(test_successful_front_led_publication_refreshes_once() == 0);
    CHECK(test_negative_front_led_write_failure_is_preserved() == 0);
    CHECK(test_missing_front_led_refresh_callback_fails_closed() == 0);
    CHECK(test_pidfile_signal_retries_only_enoent_after_readiness_wait() == 0);
    CHECK(test_switch_led_refresh_failure_is_reported() == 0);
    CHECK(test_negative_switch_led_refresh_failure_is_preserved() == 0);
    puts("detect_link LED publication/refresh and PID-file readiness retry policy: PASS");
    return 0;
}
