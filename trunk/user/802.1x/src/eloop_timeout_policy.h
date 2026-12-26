#ifndef ELOOP_TIMEOUT_POLICY_H
#define ELOOP_TIMEOUT_POLICY_H

#include <errno.h>

/*
 * Add API-sized unsigned timeout components without relying on the width
 * or usual arithmetic conversions of timeval's signed fields. In particular,
 * ILP32 long + unsigned int would otherwise wrap before microseconds carry.
 */
static inline int
eloop_timeout_add(long *seconds, long *microseconds,
                  unsigned int add_seconds, unsigned int add_microseconds,
                  long max_seconds)
{
    unsigned long long total_microseconds;
    unsigned long long total_seconds;

    if (!seconds || !microseconds || *seconds < 0 || *microseconds < 0 ||
        *microseconds >= 1000000L || max_seconds < 0 ||
        *seconds > max_seconds)
        return EINVAL;

    total_microseconds = (unsigned long long)*microseconds +
                         (unsigned long long)add_microseconds;
    total_seconds = (unsigned long long)add_seconds +
                    total_microseconds / 1000000ULL;

    if (total_seconds > (unsigned long long)(max_seconds - *seconds))
        return EOVERFLOW;

    *seconds += (long)total_seconds;
    *microseconds = (long)(total_microseconds % 1000000ULL);
    return 0;
}

#endif
