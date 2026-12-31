#ifndef LPD_FORK_FAILURE_POLICY_H
#define LPD_FORK_FAILURE_POLICY_H

#include <errno.h>
#include <sys/types.h>

typedef void (*lpd_fork_failure_rollback_fn)(void *context);

/* Preserve fork errno even when rollback operations modify errno. */
static int
lpd_handle_fork_result(pid_t childpid,
                       lpd_fork_failure_rollback_fn rollback,
                       void *context)
{
    int fork_errno;

    if (childpid >= 0)
        return 0;

    fork_errno = errno != 0 ? errno : EAGAIN;
    if (rollback == 0) {
        errno = EINVAL;
        return -1;
    }

    rollback(context);
    errno = fork_errno;
    return -1;
}

#endif /* LPD_FORK_FAILURE_POLICY_H */
