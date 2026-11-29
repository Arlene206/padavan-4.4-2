#include <errno.h>
#include <stdio.h>
#include "rc_io_retry_policy.h"
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s (errno=%d)\n", \
                __FILE__, __LINE__, #condition, errno); \
        return 1; \
    } \
} while (0)
static int
test_eintr_budget_is_bounded(void)
{
    unsigned int retries = 0, i;
    for (i = 0; i < RC_IO_MAX_EINTR_RETRIES; i++)
        CHECK(rc_io_retry_on_eintr(EINTR, &retries));
    CHECK(retries == RC_IO_MAX_EINTR_RETRIES);
    CHECK(!rc_io_retry_on_eintr(EINTR, &retries));
    CHECK(retries == RC_IO_MAX_EINTR_RETRIES);
    return 0;
}
static int
test_progress_and_non_eintr_reset_budget(void)
{
    unsigned int retries = 0, i;
    for (i = 0; i < RC_IO_MAX_EINTR_RETRIES; i++)
        CHECK(rc_io_retry_on_eintr(EINTR, &retries));
    rc_io_retry_progress(&retries);
    CHECK(retries == 0);
    CHECK(rc_io_retry_on_eintr(EINTR, &retries));
    CHECK(retries == 1);
    CHECK(!rc_io_retry_on_eintr(EIO, &retries));
    CHECK(retries == 0);
    CHECK(!rc_io_retry_on_eintr(EAGAIN, &retries));
    CHECK(retries == 0);
    return 0;
}
static int
test_null_counter_never_requests_retry(void)
{
    CHECK(!rc_io_retry_on_eintr(EINTR, NULL));
    rc_io_retry_progress(NULL);
    return 0;
}
int
main(void)
{
    CHECK(test_eintr_budget_is_bounded() == 0);
    CHECK(test_progress_and_non_eintr_reset_budget() == 0);
    CHECK(test_null_counter_never_requests_retry() == 0);
    puts("RC bounded EINTR retry policy: PASS");
    return 0;
}
