#ifndef IPROUTE2_WAITPID_POLICY_H
#define IPROUTE2_WAITPID_POLICY_H

#include <errno.h>
#include <sys/types.h>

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

#endif /* IPROUTE2_WAITPID_POLICY_H */
