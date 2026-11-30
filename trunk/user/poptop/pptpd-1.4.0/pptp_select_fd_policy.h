#ifndef PPTP_SELECT_FD_POLICY_H
#define PPTP_SELECT_FD_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/select.h>

/* Keep every descriptor used with FD_SET inside both select() bounds. */
static int pptp_select_fd_include(int *max_fd, int candidate_fd)
{
    if (max_fd == NULL || *max_fd < 0 || *max_fd >= FD_SETSIZE ||
        candidate_fd < 0 || candidate_fd >= FD_SETSIZE) {
        errno = EINVAL;
        return -1;
    }

    if (candidate_fd > *max_fd)
        *max_fd = candidate_fd;
    return 0;
}

#endif /* PPTP_SELECT_FD_POLICY_H */
