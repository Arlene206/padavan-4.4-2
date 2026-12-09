#ifndef IPROUTE2_WAITPID_POLICY_H
#define IPROUTE2_WAITPID_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

typedef pid_t (*iproute2_waitpid_fn)(pid_t child_pid, int *status,
                                    int options);

/* Blocking exact-child waits must not turn a caught signal into a false
 * command failure. Never accept a status for a different child. */
static inline pid_t
iproute2_wait_for_child(pid_t child_pid, int *status,
                        iproute2_waitpid_fn waitpid_fn)
{
    pid_t waited;

    if (child_pid <= 0 || waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        waited = waitpid_fn(child_pid, status, 0);
    } while (waited < 0 && errno == EINTR);

    if (waited != child_pid) {
        if (waited >= 0)
            errno = ECHILD;
        return -1;
    }

    return waited;
}



/* Reap already-exited children without blocking the daemon's accept loop.
 * A caught signal must not leave the child count stale until a later poll.
 * ECHILD means no waitable children remain, so reconcile the count to zero.
 * Other wait errors leave the count untouched for a later retry. */
static inline int
iproute2_reap_children(int *child_count, iproute2_waitpid_fn waitpid_fn)
{
    int reaped = 0;

    if (child_count == NULL || *child_count < 0 || waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    while (*child_count > 0) {
        int status = 0;
        pid_t waited;

        do {
            waited = waitpid_fn(-1, &status, WNOHANG);
        } while (waited < 0 && errno == EINTR);

        if (waited > 0) {
            --*child_count;
            ++reaped;
            continue;
        }
        if (waited == 0)
            return reaped;
        if (errno == ECHILD) {
            *child_count = 0;
            return reaped;
        }
        return -1;
    }

    return reaped;
}

#endif /* IPROUTE2_WAITPID_POLICY_H */
