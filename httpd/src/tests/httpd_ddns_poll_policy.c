#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "httpd_ddns_poll_policy.h"

static void
test_response_flush_failure_is_reported(void)
{
    assert(httpd_ddns_poll_response_status(0, 0) == 0);
    assert(httpd_ddns_poll_response_status(-1, EPIPE) == EPIPE);
    assert(httpd_ddns_poll_response_status(-1, 0) == EIO);
}

static void
test_pending_result_is_not_cleared(void)
{
    int should_clear = 99;

    assert(httpd_ddns_poll_should_clear(1, 0, "ddns_query",
                                        &should_clear) == 0);
    assert(should_clear == 0);
}

static void
test_completed_and_missing_results_are_cleared(void)
{
    int should_clear = 99;

    assert(httpd_ddns_poll_should_clear(1, 0, "register,200",
                                        &should_clear) == 0);
    assert(should_clear == 1);
    assert(httpd_ddns_poll_should_clear(1, 0, "connect_fail",
                                        &should_clear) == 0);
    assert(should_clear == 1);
    assert(httpd_ddns_poll_should_clear(0, 0, NULL, &should_clear) == 0);
    assert(should_clear == 1);
}

static void
test_read_errors_preserve_result_and_errno(void)
{
    int should_clear = 99;

    assert(httpd_ddns_poll_should_clear(-1, EACCES, NULL,
                                        &should_clear) == EACCES);
    assert(should_clear == 0);
    assert(httpd_ddns_poll_should_clear(-1, 0, NULL,
                                        &should_clear) == EIO);
    assert(should_clear == 0);
    assert(httpd_ddns_poll_should_clear(2, 0, NULL,
                                        &should_clear) == EIO);
    assert(should_clear == 0);
    assert(httpd_ddns_poll_should_clear(1, 0, NULL,
                                        &should_clear) == EIO);
    assert(should_clear == 0);
}

static void
test_clear_only_when_reported_value_is_unchanged(void)
{
    int clear = 99;
    assert(httpd_ddns_poll_clear_matches(1, 0, "register,200",
                                         "register,200", &clear) == 0);
    assert(clear == 1);
    assert(httpd_ddns_poll_clear_matches(1, 0, "ddns_query",
                                         "register,200", &clear) == 0);
    assert(clear == 0);
    assert(httpd_ddns_poll_clear_matches(1, 0, "register,203",
                                         "register,200", &clear) == 0);
    assert(clear == 0);
    assert(httpd_ddns_poll_clear_matches(0, 0, NULL,
                                         "register,200", &clear) == 0);
    assert(clear == 0);
}

static void
test_compare_clear_read_errors_fail_closed(void)
{
    int clear = 99;
    assert(httpd_ddns_poll_clear_matches(-1, EACCES, NULL,
                                         "register,200", &clear) == EACCES);
    assert(clear == 0);
    assert(httpd_ddns_poll_clear_matches(-1, 0, NULL,
                                         "register,200", &clear) == EIO);
    assert(clear == 0);
    assert(httpd_ddns_poll_clear_matches(2, 0, NULL,
                                         "register,200", &clear) == EIO);
    assert(clear == 0);
    assert(httpd_ddns_poll_clear_matches(1, 0, NULL,
                                         "register,200", &clear) == EIO);
    assert(clear == 0);
    assert(httpd_ddns_poll_clear_matches(1, 0, "register,200",
                                         NULL, &clear) == EINVAL);
    assert(clear == 0);
}

static void
test_invalid_output_pointer_fails_closed(void)
{
    assert(httpd_ddns_poll_should_clear(1, 0, "register,200",
                                        NULL) == EINVAL);
}

int
main(void)
{
    test_response_flush_failure_is_reported();
    test_pending_result_is_not_cleared();
    test_completed_and_missing_results_are_cleared();
    test_read_errors_preserve_result_and_errno();
    test_clear_only_when_reported_value_is_unchanged();
    test_compare_clear_read_errors_fail_closed();
    test_invalid_output_pointer_fails_closed();
    puts("HTTPD DDNS result poll checked-read policy: PASS");
    return 0;
}
