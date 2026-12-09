#ifndef RP_L2TP_WAITPID_POLICY_H
#define RP_L2TP_WAITPID_POLICY_H

#include <errno.h>
#include <sys/types.h>

typedef pid_t (*rp_l2tp_waitpid_fn)(pid_t child, int *status, int options);

/*
 * SIGCHLD is consumed by the libevent self-pipe before this synchronous
 * reaper runs. An unrelated caught signal may still interrupt waitpid(); do
 * not treat EINTR as an empty child queue or the exited child can stay zombie.
 */
static inline pid_t
rp_l2tp_waitpid_retry(pid_t child, int *status, int options,
                      rp_l2tp_waitpid_fn waitpid_fn)
{
    pid_t waited;

    if (waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        waited = waitpid_fn(child, status, options);
    } while (waited < 0 && errno == EINTR);

    return waited;
}

#endif /* RP_L2TP_WAITPID_POLICY_H */
