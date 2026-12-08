#ifndef PPTPD_SELECT_FD_POLICY_H
#define PPTPD_SELECT_FD_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/select.h>
#include <sys/time.h>

/* FD_SET/FD_ISSET index a fixed-size bitset; reject descriptors outside it. */
static inline int
pptpd_select_fd_is_safe(int fd)
{
        return fd >= 0 && fd < FD_SETSIZE;
}

/* Add one descriptor and maintain select()'s nfds argument (max fd + 1). */
static inline int
pptpd_select_add_fd(fd_set *read_set, int fd, int *max_nfds)
{
        if (read_set == NULL || max_nfds == NULL || *max_nfds < 0 ||
            !pptpd_select_fd_is_safe(fd)) {
                errno = EINVAL;
                return -1;
        }
        FD_SET(fd, read_set);
        if (fd >= *max_nfds)
                *max_nfds = fd + 1;
        return 0;
}

/*
 * select() may modify descriptor sets even when interrupted. Call this helper
 * immediately before every attempt so retries never reuse a stale bitmap.
 */
static inline int
pptpd_select_prepare_read_set(fd_set *read_set, int watched_fd, int signal_fd,
                              int watch_enabled, int *max_fd)
{
        int highest;

        if (read_set == NULL || max_fd == NULL ||
            !pptpd_select_fd_is_safe(signal_fd) ||
            (watch_enabled && !pptpd_select_fd_is_safe(watched_fd))) {
                errno = EINVAL;
                return -1;
        }

        FD_ZERO(read_set);
        FD_SET(signal_fd, read_set);
        highest = signal_fd;
        if (watch_enabled) {
                FD_SET(watched_fd, read_set);
                if (watched_fd > highest)
                        highest = watched_fd;
        }
        *max_fd = highest;
        return 0;
}

/*
 * Return 1 with the remaining relative timeout, 0 when the original deadline
 * has expired, or -1 for invalid/backward clock observations.
 */
static inline int
pptpd_select_timeout_remaining(const struct timeval *started_at,
                               int timeout_seconds,
                               const struct timeval *now,
                               struct timeval *remaining)
{
        time_t elapsed_seconds;
        long elapsed_microseconds;

        if (started_at == NULL || now == NULL || remaining == NULL ||
            started_at->tv_usec < 0 || started_at->tv_usec >= 1000000 ||
            now->tv_usec < 0 || now->tv_usec >= 1000000) {
                errno = EINVAL;
                return -1;
        }
        if (timeout_seconds <= 0) {
                remaining->tv_sec = 0;
                remaining->tv_usec = 0;
                return 0;
        }
        if (now->tv_sec < started_at->tv_sec ||
            (now->tv_sec == started_at->tv_sec &&
             now->tv_usec < started_at->tv_usec)) {
                errno = EINVAL;
                return -1;
        }

        elapsed_seconds = now->tv_sec - started_at->tv_sec;
        elapsed_microseconds = (long)now->tv_usec -
                               (long)started_at->tv_usec;
        if (elapsed_microseconds < 0) {
                elapsed_seconds--;
                elapsed_microseconds += 1000000L;
        }

        remaining->tv_sec = (time_t)timeout_seconds - elapsed_seconds;
        remaining->tv_usec = 0L - elapsed_microseconds;
        if (remaining->tv_usec < 0) {
                remaining->tv_sec--;
                remaining->tv_usec += 1000000L;
        }
        if (remaining->tv_sec < 0 ||
            (remaining->tv_sec == 0 && remaining->tv_usec == 0)) {
                remaining->tv_sec = 0;
                remaining->tv_usec = 0;
                return 0;
        }
        return 1;
}

#endif
