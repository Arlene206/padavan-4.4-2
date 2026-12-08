#ifndef PPTPD_SELECT_FD_POLICY_H
#define PPTPD_SELECT_FD_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/select.h>

/* FD_SET/FD_ISSET index a fixed-size bitset; reject descriptors outside it. */
static inline int
pptpd_select_fd_is_safe(int fd)
{
        return fd >= 0 && fd < FD_SETSIZE;
}

/*
 * select() may modify descriptor sets even when interrupted. Call this helper
 * immediately before every attempt so retries never reuse a stale bitmap.
 */
static inline int
pptpd_select_prepare_read_set(fd_set *read_set, int host_fd, int signal_fd,
                              int listen_enabled, int *max_fd)
{
        int highest;

        if (read_set == NULL || max_fd == NULL ||
            !pptpd_select_fd_is_safe(signal_fd) ||
            (listen_enabled && !pptpd_select_fd_is_safe(host_fd))) {
                errno = EINVAL;
                return -1;
        }

        FD_ZERO(read_set);
        FD_SET(signal_fd, read_set);
        highest = signal_fd;
        if (listen_enabled) {
                FD_SET(host_fd, read_set);
                if (host_fd > highest)
                        highest = host_fd;
        }
        *max_fd = highest;
        return 0;
}

#endif
