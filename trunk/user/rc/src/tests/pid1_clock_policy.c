#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "pid1_clock_policy.h"

typedef struct {
    int read_calls;
    int local_calls;
    int make_calls;
    int set_calls;
    int read_error;
    int local_error;
    int make_error;
    int set_error;
    int local_year;
    int observed_year;
    time_t current_time;
    time_t make_result;
    time_t set_value;
} clock_fixture_t;

static clock_fixture_t fixture;

static time_t
fake_read_time(time_t *value)
{
    fixture.read_calls++;
    if (fixture.read_error != 0) {
        errno = fixture.read_error;
        return (time_t)-1;
    }
    if (value != NULL)
        *value = fixture.current_time;
    return fixture.current_time;
}

static struct tm *
fake_to_local_time(const time_t *value, struct tm *broken_down)
{
    (void)value;
    fixture.local_calls++;
    if (fixture.local_error != 0) {
        errno = fixture.local_error;
        return NULL;
    }
    memset(broken_down, 0, sizeof(*broken_down));
    broken_down->tm_year = fixture.local_year;
    broken_down->tm_mon = 0;
    broken_down->tm_mday = 1;
    return broken_down;
}

static time_t
fake_make_time(struct tm *broken_down)
{
    fixture.make_calls++;
    fixture.observed_year = broken_down->tm_year;
    if (fixture.make_error != 0) {
        errno = fixture.make_error;
        return (time_t)-1;
    }
    return fixture.make_result;
}

static int
fake_set_system_time(const time_t *value)
{
    fixture.set_calls++;
    fixture.set_value = *value;
    if (fixture.set_error != 0) {
        errno = fixture.set_error;
        return -1;
    }
    return 0;
}

static const pid1_clock_ops_t fake_ops = {
    fake_read_time,
    fake_to_local_time,
    fake_make_time,
    fake_set_system_time
};

static void
reset_fixture(void)
{
    memset(&fixture, 0, sizeof(fixture));
    fixture.current_time = (time_t)1700000000;
    fixture.local_year = 100;
    fixture.make_result = (time_t)1420070400;
}

static void
test_normalizes_invalid_clock(void)
{
    int status;

    reset_fixture();
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == 0);
    assert(fixture.read_calls == 1);
    assert(fixture.local_calls == 1);
    assert(fixture.make_calls == 1);
    assert(fixture.set_calls == 1);
    assert(fixture.observed_year == 115);
    assert(fixture.set_value == fixture.make_result);
}

static void
test_preserves_valid_rtc_clock(void)
{
    int status;

    reset_fixture();
    fixture.local_year = 125;
    status = pid1_clock_initialize(&fake_ops, 1, 2015);
    assert(status == 0);
    assert(fixture.read_calls == 1);
    assert(fixture.local_calls == 1);
    assert(fixture.make_calls == 0);
    assert(fixture.set_calls == 0);
}

static void
test_time_read_failure_stops_before_conversion(void)
{
    int status;

    reset_fixture();
    fixture.read_error = EACCES;
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == EACCES);
    assert(fixture.read_calls == 1);
    assert(fixture.local_calls == 0);
    assert(fixture.make_calls == 0);
    assert(fixture.set_calls == 0);
}

static void
test_localtime_failure_stops_before_make_or_set(void)
{
    int status;

    reset_fixture();
    fixture.local_error = ERANGE;
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == ERANGE);
    assert(fixture.local_calls == 1);
    assert(fixture.make_calls == 0);
    assert(fixture.set_calls == 0);
}

static void
test_mktime_failure_is_reported(void)
{
    int status;

    reset_fixture();
    fixture.make_error = EOVERFLOW;
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == EOVERFLOW);
    assert(fixture.make_calls == 1);
    assert(fixture.set_calls == 0);
}

static void
test_mktime_failure_without_errno_uses_overflow(void)
{
    int status;

    reset_fixture();
    fixture.make_result = (time_t)-1;
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == EOVERFLOW);
    assert(fixture.set_calls == 0);
}

static void
test_settime_failure_is_reported(void)
{
    int status;

    reset_fixture();
    fixture.set_error = EPERM;
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == EPERM);
    assert(fixture.make_calls == 1);
    assert(fixture.set_calls == 1);
}

static void
test_minus_one_time_value_with_clear_errno_is_valid(void)
{
    int status;

    reset_fixture();
    fixture.current_time = (time_t)-1;
    fixture.local_year = 69;
    status = pid1_clock_initialize(&fake_ops, 0, 2015);
    assert(status == 0);
    assert(fixture.local_calls == 1);
    assert(fixture.make_calls == 1);
    assert(fixture.set_calls == 1);
}

static void
test_invalid_operations_and_year_are_rejected(void)
{
    int status;

    reset_fixture();
    status = pid1_clock_initialize(NULL, 0, 2015);
    assert(status == EINVAL);
    status = pid1_clock_initialize(&fake_ops, 0, 1900);
    assert(status == EINVAL);
}

int
main(void)
{
    test_normalizes_invalid_clock();
    test_preserves_valid_rtc_clock();
    test_time_read_failure_stops_before_conversion();
    test_localtime_failure_stops_before_make_or_set();
    test_mktime_failure_is_reported();
    test_mktime_failure_without_errno_uses_overflow();
    test_settime_failure_is_reported();
    test_minus_one_time_value_with_clear_errno_is_valid();
    test_invalid_operations_and_year_are_rejected();
    puts("PID 1 clock initialization error-propagation regression: PASS");
    return 0;
}
