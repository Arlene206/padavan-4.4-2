#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "../comgt_sleep_policy.h"

static int sleep_calls;
static struct timespec sleep_requests[4];

static int
interrupted_once_sleeper(const struct timespec *request,
                         struct timespec *remaining)
{
    assert(sleep_calls < 4);
    sleep_requests[sleep_calls] = *request;
    ++sleep_calls;
    if (sleep_calls == 1) {
        remaining->tv_sec = 1;
        remaining->tv_nsec = 250000000L;
        errno = EINTR;
        return -1;
    }
    remaining->tv_sec = 0;
    remaining->tv_nsec = 0;
    return 0;
}

static int
interrupted_twice_sleeper(const struct timespec *request,
                          struct timespec *remaining)
{
    assert(sleep_calls < 4);
    sleep_requests[sleep_calls] = *request;
    ++sleep_calls;
    if (sleep_calls < 3) {
        remaining->tv_sec = 0;
        remaining->tv_nsec = 500000000L - (long)(sleep_calls - 1) * 100000000L;
        errno = EINTR;
        return -1;
    }
    remaining->tv_sec = 0;
    remaining->tv_nsec = 0;
    return 0;
}

static int
interrupted_to_zero_sleeper(const struct timespec *request,
                            struct timespec *remaining)
{
    (void)request;
    ++sleep_calls;
    remaining->tv_sec = 0;
    remaining->tv_nsec = 0;
    errno = EINTR;
    return -1;
}

static int
failing_sleeper(const struct timespec *request, struct timespec *remaining)
{
    (void)request;
    (void)remaining;
    ++sleep_calls;
    errno = EINVAL;
    return -1;
}

static void
test_sleep_restarts_with_reported_remaining_time(void)
{
    sleep_calls = 0;
    assert(comgt_sleep_microseconds_with(2300000UL,
                                         interrupted_once_sleeper) == 0);
    assert(sleep_calls == 2);
    assert(sleep_requests[0].tv_sec == 2);
    assert(sleep_requests[0].tv_nsec == 300000000L);
    assert(sleep_requests[1].tv_sec == 1);
    assert(sleep_requests[1].tv_nsec == 250000000L);
}

static void
test_sleep_retries_repeated_interruptions(void)
{
    sleep_calls = 0;
    assert(comgt_sleep_microseconds_with(1000000UL,
                                         interrupted_twice_sleeper) == 0);
    assert(sleep_calls == 3);
    assert(sleep_requests[0].tv_sec == 1);
    assert(sleep_requests[1].tv_sec == 0);
    assert(sleep_requests[1].tv_nsec == 500000000L);
    assert(sleep_requests[2].tv_nsec == 300000000L);
}

static void
test_sleep_accepts_interruption_after_deadline(void)
{
    sleep_calls = 0;
    assert(comgt_sleep_seconds_with(1UL,
                                   interrupted_to_zero_sleeper) == 0);
    assert(sleep_calls == 1);
}

static void
test_sleep_preserves_non_interruption_errors(void)
{
    sleep_calls = 0;
    errno = 0;
    assert(comgt_sleep_seconds_with(1UL, failing_sleeper) == -1);
    assert(sleep_calls == 1);
    assert(errno == EINVAL);
}

static void
test_sleep_rejects_invalid_arguments_and_overflow(void)
{
    struct timespec invalid;
    int (*sleep_fn)(const struct timespec *, struct timespec *) =
        interrupted_once_sleeper;

    invalid.tv_sec = 0;
    invalid.tv_nsec = 1000000000L;
    errno = 0;
    assert(comgt_sleep_timespec_with(&invalid, sleep_fn) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(comgt_sleep_timespec_with(NULL, sleep_fn) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(comgt_sleep_seconds_with((unsigned long)LONG_MAX + 1UL,
                                    sleep_fn) == -1);
    assert(errno == ERANGE);
}

int
main(void)
{
    test_sleep_restarts_with_reported_remaining_time();
    test_sleep_retries_repeated_interruptions();
    test_sleep_accepts_interruption_after_deadline();
    test_sleep_preserves_non_interruption_errors();
    test_sleep_rejects_invalid_arguments_and_overflow();
    puts("COMGT signal-resilient sleep regression: PASS");
    return 0;
}
