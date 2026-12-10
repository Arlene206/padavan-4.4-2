#ifndef COMGT_DURATION_POLICY_H
#define COMGT_DURATION_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>

/*
 * Parse a non-negative seconds value into hundredths, preserving the old
 * conversion's small epsilon used to compensate for decimal float error.
 * Bound the result to INT_MAX because legacy callers store it in int locals.
 */
static int
comgt_duration_parse(const char *token, unsigned long *centiseconds)
{
    char *end;
    double seconds;
    double scaled;

    if (token == NULL || centiseconds == NULL) {
        errno = EINVAL;
        return -1;
    }

    errno = 0;
    seconds = strtod(token, &end);
    if (end == token || *end != '\0' || seconds != seconds || seconds < 0.0) {
        errno = EINVAL;
        return -1;
    }
    if (errno == ERANGE)
        return -1;

    scaled = seconds * 100.0 + 0.001;
    if (scaled >= (double)INT_MAX + 1.0) {
        errno = ERANGE;
        return -1;
    }

    *centiseconds = (unsigned long)scaled;
    return 0;
}

/*
 * Compare a modulo-unsigned-long clock sample against an absolute deadline.
 * Accepted intervals are at most INT_MAX centiseconds, less than half the
 * range even on 32-bit targets, so the forward distance is unambiguous.
 */
static int
comgt_time_before(unsigned long now, unsigned long deadline)
{
    unsigned long remaining = deadline - now;

    return remaining != 0UL && remaining <= ULONG_MAX / 2UL;
}

/* Convert a monotonic timestamp into COMGT hundredths from an anchor. */
static int
comgt_htime_value(const struct timespec *now, unsigned long start_seconds,
                  unsigned long offset, unsigned long *value)
{
    unsigned long elapsed_seconds;

    if (!now || !value || now->tv_sec < 0 || now->tv_nsec < 0 ||
        now->tv_nsec >= 1000000000L) {
        errno = EINVAL;
        return -1;
    }

    elapsed_seconds = (unsigned long)now->tv_sec - start_seconds;
    *value = 100UL * elapsed_seconds +
             (unsigned long)(now->tv_nsec / 10000000L) - offset;
    return 0;
}

/* Anchor htime to the supplied monotonic sample and requested counter value. */
static int
comgt_htime_set(const struct timespec *now, unsigned long value,
                unsigned long *start_seconds, unsigned long *offset)
{
    if (!now || !start_seconds || !offset ||
        now->tv_sec < 0 || now->tv_nsec < 0 ||
        now->tv_nsec >= 1000000000L) {
        errno = EINVAL;
        return -1;
    }

    *start_seconds = (unsigned long)now->tv_sec;
    *offset = (unsigned long)(now->tv_nsec / 10000000L) - value;
    return 0;
}

/* Convert hundredths of a second to a signed-long microsecond delay safely. */
static int
comgt_duration_to_microseconds(unsigned long centiseconds, long *microseconds)
{
    if (microseconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (centiseconds > (unsigned long)LONG_MAX / 10000UL) {
        errno = ERANGE;
        return -1;
    }

    *microseconds = (long)(centiseconds * 10000UL);
    return 0;
}

#endif /* COMGT_DURATION_POLICY_H */
