#ifndef PADAVAN_PID1_CLOCK_POLICY_H
#define PADAVAN_PID1_CLOCK_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <time.h>

typedef struct {
    time_t (*read_time)(time_t *);
    struct tm *(*to_local_time)(const time_t *, struct tm *);
    time_t (*make_time)(struct tm *);
    int (*set_system_time)(const time_t *);
} pid1_clock_ops_t;

/*
 * Normalize an invalid clock to the firmware's minimum build year. When the
 * kernel imported a valid RTC value, retain it. Return a positive errno and
 * stop at the first failed clock operation; callers may then mark boot as
 * degraded without using an uninitialized struct tm.
 */
static int
pid1_clock_initialize(const pid1_clock_ops_t *ops, int rtc_hctosys,
                      int minimum_year)
{
    struct tm broken_down;
    time_t current_time;
    time_t normalized_time;

    if (ops == NULL || ops->read_time == NULL ||
        ops->to_local_time == NULL || ops->make_time == NULL ||
        ops->set_system_time == NULL || minimum_year <= 1900)
        return EINVAL;

    errno = 0;
    current_time = ops->read_time(NULL);
    if (current_time == (time_t)-1 && errno != 0)
        return errno;

    errno = 0;
    if (ops->to_local_time(&current_time, &broken_down) == NULL)
        return errno > 0 ? errno : EIO;

    if (rtc_hctosys && broken_down.tm_year >= minimum_year - 1900)
        return 0;

    broken_down.tm_year = minimum_year - 1900;
    errno = 0;
    normalized_time = ops->make_time(&broken_down);
    if (normalized_time == (time_t)-1)
        return errno > 0 ? errno : EOVERFLOW;

    errno = 0;
    if (ops->set_system_time(&normalized_time) != 0)
        return errno > 0 ? errno : EIO;

    return 0;
}

#endif /* PADAVAN_PID1_CLOCK_POLICY_H */
