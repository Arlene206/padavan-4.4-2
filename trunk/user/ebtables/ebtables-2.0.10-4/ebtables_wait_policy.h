#ifndef EBTABLES_WAIT_POLICY_H
#define EBTABLES_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

typedef pid_t (*ebtables_waitpid_callback)(pid_t child, int *status,
                                          int options);

/*
 * Wait for the exact modprobe child, preserving EINTR retries and propagating
 * exec/module-loader failure to the caller. A blocking waitpid(child, ...)
 * must either reap that child or report an error; it must never reap a
 * different child owned by the caller.
 */
static inline int
ebtables_wait_for_child(pid_t child, int *status,
                        ebtables_waitpid_callback waitpid_fn)
{
    pid_t waited;

    if (child <= 0 || status == NULL || waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        waited = waitpid_fn(child, status, 0);
    } while (waited < 0 && errno == EINTR);

    if (waited < 0)
        return -1;
    if (waited != child) {
        errno = ECHILD;
        return -1;
    }
    if (!WIFEXITED(*status) || WEXITSTATUS(*status) != 0) {
        errno = EIO;
        return -1;
    }

    return 0;
}

#endif /* EBTABLES_WAIT_POLICY_H */
