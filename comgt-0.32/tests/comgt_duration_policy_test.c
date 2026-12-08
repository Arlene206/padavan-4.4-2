#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "../comgt_duration_policy.h"

static void test_decimal_values_and_legacy_precision(void)
{
    unsigned long value = 99;

    assert(comgt_duration_parse("0.05", &value) == 0 && value == 5UL);
    assert(comgt_duration_parse("1", &value) == 0 && value == 100UL);
    assert(comgt_duration_parse(".5", &value) == 0 && value == 50UL);
    assert(comgt_duration_parse("1.", &value) == 0 && value == 100UL);
    assert(comgt_duration_parse("1e2", &value) == 0 && value == 10000UL);
    /* Existing +0.00001 second adjustment is +0.001 centisecond. */
    assert(comgt_duration_parse("0.00999", &value) == 0 && value == 1UL);
    assert(comgt_duration_parse("0.00998", &value) == 0 && value == 0UL);
    assert(comgt_duration_parse("21474836.47", &value) == 0 &&
           value == (unsigned long)INT_MAX);
}

static void test_bad_values_fail_closed_and_preserve_output(void)
{
    unsigned long value = 123UL;
    const char *bad[] = {
        "", "x", "1tail", "-1", "-0.5", "nan", "-inf", "1e9999"
    };
    size_t i;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        errno = 0;
        assert(comgt_duration_parse(bad[i], &value) == -1);
        assert(value == 123UL);
    }

    errno = 0;
    assert(comgt_duration_parse("21474836.48", &value) == -1);
    assert(errno == ERANGE && value == 123UL);

    errno = 0;
    assert(comgt_duration_parse("1", NULL) == -1);
    assert(errno == EINVAL);
}

static void test_microsecond_conversion_bounds(void)
{
    long microseconds = -7L;

    assert(comgt_duration_to_microseconds(5UL, &microseconds) == 0);
    assert(microseconds == 50000L);
    assert(comgt_duration_to_microseconds(0UL, &microseconds) == 0);
    assert(microseconds == 0L);

    errno = 0;
    assert(comgt_duration_to_microseconds((unsigned long)LONG_MAX / 10000UL + 1UL,
                                          &microseconds) == -1);
    assert(errno == ERANGE);
    assert(comgt_duration_to_microseconds(1UL, NULL) == -1);
}

static void test_wrap_safe_deadline_comparison(void)
{
    assert(comgt_time_before(10UL, 20UL));
    assert(!comgt_time_before(20UL, 10UL));
    assert(!comgt_time_before(10UL, 10UL));

    /* Deadlines crossing ULONG_MAX remain in the future. */
    assert(comgt_time_before(ULONG_MAX - 5UL, 5UL));
    assert(comgt_time_before(ULONG_MAX - 1UL, 0UL));
    assert(!comgt_time_before(5UL, ULONG_MAX - 5UL));
    assert(!comgt_time_before(0UL, ULONG_MAX - 1UL));

    /* Distances beyond half-range are ambiguous and fail closed. */
    assert(!comgt_time_before(0UL, ULONG_MAX / 2UL + 1UL));
}

static void test_monotonic_htime_anchor_and_progress(void)
{
    struct timespec now;
    unsigned long start = 0UL, offset = 0UL, value = 999UL;

    now.tv_sec = 100;
    now.tv_nsec = 230000000L;
    assert(comgt_htime_set(&now, 0UL, &start, &offset) == 0);
    assert(start == 100UL);
    assert(comgt_htime_value(&now, start, offset, &value) == 0);
    assert(value == 0UL);

    now.tv_nsec = 450000000L;
    assert(comgt_htime_value(&now, start, offset, &value) == 0);
    assert(value == 22UL);

    assert(comgt_htime_set(&now, 123UL, &start, &offset) == 0);
    assert(comgt_htime_value(&now, start, offset, &value) == 0);
    assert(value == 123UL);

    now.tv_sec = 101;
    assert(comgt_htime_value(&now, start, offset, &value) == 0);
    assert(value == 223UL);
}

static void test_monotonic_htime_invalid_samples(void)
{
    struct timespec now;
    unsigned long start = 7UL, offset = 9UL, value = 11UL;

    now.tv_sec = 1;
    now.tv_nsec = 1000000000L;
    errno = 0;
    assert(comgt_htime_value(&now, start, offset, &value) == -1);
    assert(errno == EINVAL && value == 11UL);
    errno = 0;
    assert(comgt_htime_set(&now, 0UL, &start, &offset) == -1);
    assert(errno == EINVAL && start == 7UL && offset == 9UL);
}

int main(void)
{
    test_decimal_values_and_legacy_precision();
    test_bad_values_fail_closed_and_preserve_output();
    test_microsecond_conversion_bounds();
    test_wrap_safe_deadline_comparison();
    test_monotonic_htime_anchor_and_progress();
    test_monotonic_htime_invalid_samples();
    puts("COMGT duration parsing and conversion regression: PASS");
    return 0;
}
