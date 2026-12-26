#include <stdio.h>
#include <errno.h>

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
    CHECK(test_switch_led_refresh_failure_is_reported() == 0);
    CHECK(test_negative_switch_led_refresh_failure_is_preserved() == 0);
    puts("detect_link LED publication/refresh policy: PASS");
    return 0;
}
