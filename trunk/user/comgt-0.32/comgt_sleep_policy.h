#ifndef COMGT_SLEEP_POLICY_H
#define COMGT_SLEEP_POLICY_H

#include <errno.h>
#include <limits.h>
#include <time.h>

/*
 * Complete the requested monotonic-relative delay across signals. nanosleep()
 * reports the remaining interval on EINTR; restarting with that value avoids
 * shortening modem pacing and script sleeps when an unrelated signal arrives.
 */
static inline int
comgt_sleep_timespec_with(const struct timespec *duration,
                          int (*sleeper)(const struct timespec *,
                                         struct timespec *))
{
    struct timespec request;
    struct timespec remaining;

    if (!duration || !sleeper || duration->tv_sec < 0 ||
        duration->tv_nsec < 0 || duration->tv_nsec >= 1000000000L) {
        errno = EINVAL;
        return -1;
    }

    request = *duration;
    for (;;) {
        if (sleeper(&request, &remaining) == 0)
            return 0;
        if (errno != EINTR)
            return -1;
        if (remaining.tv_sec < 0 || remaining.tv_nsec < 0 ||
            remaining.tv_nsec >= 1000000000L) {
            errno = EIO;
            return -1;
        }
        if (remaining.tv_sec == 0 && remaining.tv_nsec == 0)
            return 0;
        request = remaining;
    }
}

static inline int
comgt_sleep_microseconds_with(unsigned long microseconds,
                              int (*sleeper)(const struct timespec *,
                                             struct timespec *))
{
    struct timespec request;
    unsigned long seconds = microseconds / 1000000UL;

    if (seconds > (unsigned long)LONG_MAX) {
        errno = ERANGE;
        return -1;
    }
    request.tv_sec = (time_t)seconds;
    request.tv_nsec = (long)(microseconds % 1000000UL) * 1000L;
    return comgt_sleep_timespec_with(&request, sleeper);
}

static inline int
comgt_sleep_seconds_with(unsigned long seconds,
                         int (*sleeper)(const struct timespec *,
                                        struct timespec *))
{
    struct timespec request;

    if (seconds > (unsigned long)LONG_MAX) {
        errno = ERANGE;
        return -1;
    }
    request.tv_sec = (time_t)seconds;
    request.tv_nsec = 0;
    return comgt_sleep_timespec_with(&request, sleeper);
}

static inline int
comgt_sleep_microseconds(unsigned long microseconds)
{
    return comgt_sleep_microseconds_with(microseconds, nanosleep);
}

static inline int
comgt_sleep_seconds(unsigned long seconds)
{
    return comgt_sleep_seconds_with(seconds, nanosleep);
}

#endif /* COMGT_SLEEP_POLICY_H */
