#include <errno.h>
#include <stdio.h>

#include "wireless_auth_start_rollback_policy.h"

static int
expect_status(const char *name, int start_status, int auth_stop_status,
              int radio_stop_status, int expected_status)
{
    int actual_status = wireless_auth_start_rollback_status(
        start_status, auth_stop_status, radio_stop_status);

    if (actual_status != expected_status) {
        fprintf(stderr,
                "wireless auth rollback regression: %s returned %d, expected %d\n",
                name, actual_status, expected_status);
        return 1;
    }
    return 0;
}

static int
test_authenticator_stop_requires_confirmed_radio_shutdown(void)
{
    /* The same confirmed-radio-down rule protects boot rollback and shutdown. */
    return wireless_auth_cleanup_authenticator_allowed(0) &&
           !wireless_auth_cleanup_authenticator_allowed(-EIO) &&
           !wireless_auth_cleanup_authenticator_allowed(EBUSY) ? 0 : 1;
}

static int
test_successful_start_is_not_rolled_back(void)
{
    return expect_status("successful start", 0, -EIO, -EIO, 0);
}

static int
test_complete_rollback_is_recoverable(void)
{
    return expect_status("complete rollback", -EIO, 0, 0, 0);
}

static int
test_authenticator_stop_failure_is_fatal_after_radio_shutdown(void)
{
    return expect_status("authenticator stop failure", -EIO, -EBUSY, 0, -EBUSY);
}

static int
test_positive_authenticator_stop_failure_is_fatal_after_radio_shutdown(void)
{
    return expect_status("positive authenticator stop failure", -EIO, EBUSY, 0, EBUSY);
}

static int
test_radio_shutdown_failure_is_fatal(void)
{
    return expect_status("radio shutdown failure", -EIO, -ECANCELED, -EIO, -EIO);
}

static int
test_positive_radio_shutdown_failure_is_fatal(void)
{
    return expect_status("positive radio shutdown failure", -EIO, -ECANCELED, EBUSY, EBUSY);
}

static int
test_radio_error_precedes_skipped_authenticator_cleanup(void)
{
    return expect_status("radio error before skipped auth stop",
                         -EIO, -ECANCELED, -ENODEV, -ENODEV);
}

static int
test_first_cleanup_error_is_preserved(void)
{
    return expect_status("first cleanup error", -EIO, -EBUSY, -EIO, -EIO);
}

static int
test_rollback_errno_follows_the_primary_cleanup_failure(void)
{
    return wireless_auth_start_rollback_operation_errno(
               -EIO, ENODEV, EBUSY) == ENODEV &&
           wireless_auth_start_rollback_operation_errno(
               0, ENODEV, EBUSY) == EBUSY ? 0 : 1;
}

static int
test_next_band_allowed_after_complete_rollback(void)
{
    return wireless_auth_start_next_band_allowed(0) ? 0 : 1;
}

static int
test_next_band_blocked_after_incomplete_rollback(void)
{
    return !wireless_auth_start_next_band_allowed(-EBUSY) &&
           !wireless_auth_start_next_band_allowed(EIO) ? 0 : 1;
}

int
main(void)
{
    if (test_authenticator_stop_requires_confirmed_radio_shutdown() != 0)
        return 1;
    if (test_successful_start_is_not_rolled_back() != 0)
        return 1;
    if (test_complete_rollback_is_recoverable() != 0)
        return 1;
    if (test_authenticator_stop_failure_is_fatal_after_radio_shutdown() != 0)
        return 1;
    if (test_positive_authenticator_stop_failure_is_fatal_after_radio_shutdown() != 0)
        return 1;
    if (test_radio_shutdown_failure_is_fatal() != 0)
        return 1;
    if (test_positive_radio_shutdown_failure_is_fatal() != 0)
        return 1;
    if (test_radio_error_precedes_skipped_authenticator_cleanup() != 0)
        return 1;
    if (test_first_cleanup_error_is_preserved() != 0)
        return 1;
    if (test_rollback_errno_follows_the_primary_cleanup_failure() != 0)
        return 1;
    if (test_next_band_allowed_after_complete_rollback() != 0)
        return 1;
    if (test_next_band_blocked_after_incomplete_rollback() != 0)
        return 1;

    puts("Wireless 802.1X failed-start rollback policy: PASS");
    return 0;
}
