#ifndef COMGT_DURATION_POLICY_H
#define COMGT_DURATION_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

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
