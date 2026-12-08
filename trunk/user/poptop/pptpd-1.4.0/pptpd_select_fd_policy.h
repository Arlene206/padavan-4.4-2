#ifndef PPTPD_SELECT_FD_POLICY_H
#define PPTPD_SELECT_FD_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>

/* FD_SET/FD_ISSET index a fixed-size bitset; reject descriptors outside it. */
static inline int
pptpd_select_fd_is_safe(int fd)
{
        return fd >= 0 && fd < FD_SETSIZE;
}

/*
 * TCP is a byte stream: readiness at the default receive low-water mark can
 * expose only a prefix of the fixed PPTP header. Temporarily require the whole
 * header before select() reports the accepted socket readable.
 */
static inline int
pptpd_select_set_receive_low_water(int fd, int minimum_bytes,
                                   int *previous_value)
{
        socklen_t option_length;

        if (fd < 0 || minimum_bytes <= 0 || previous_value == NULL) {
                errno = EINVAL;
                return -1;
        }

        option_length = (socklen_t)sizeof(*previous_value);
        if (getsockopt(fd, SOL_SOCKET, SO_RCVLOWAT, previous_value,
                       &option_length) != 0)
                return -1;
        if (option_length != (socklen_t)sizeof(*previous_value) ||
            *previous_value <= 0) {
                errno = EPROTO;
                return -1;
        }

        return setsockopt(fd, SOL_SOCKET, SO_RCVLOWAT, &minimum_bytes,
                          (socklen_t)sizeof(minimum_bytes));
}

static inline int
pptpd_select_restore_receive_low_water(int fd, int previous_value)
{
        if (fd < 0 || previous_value <= 0) {
                errno = EINVAL;
                return -1;
        }
        return setsockopt(fd, SOL_SOCKET, SO_RCVLOWAT, &previous_value,
                          (socklen_t)sizeof(previous_value));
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
