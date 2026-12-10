#ifndef TRANSFORMER_CHILD_WAIT_POLICY_H
#define TRANSFORMER_CHILD_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

typedef pid_t (*bb_transformer_waitpid_fn)(pid_t child, int *status,
                                           int options);

/*
 * Check all transformer children. In normal archive completion (signo == 0)
 * wait for every remaining child; when called from a signal path, only reap
 * children that are already ready. Never inspect status after waitpid returns
 * zero, since that result leaves the caller's status storage unchanged.
 */
static inline int
bb_transformer_check_children(int signo,
                              bb_transformer_waitpid_fn waitpid_fn)
{
    int options = signo ? WNOHANG : 0;
    int saw_child_error = 0;

    if (waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        int status = 0;
        pid_t waited;

        do {
            waited = waitpid_fn(-1, &status, options);
        } while (waited < 0 && errno == EINTR);

        if (waited < 0) {
            if (errno == ECHILD)
                return saw_child_error;
            return -1;
        }
        if (waited == 0)
            return saw_child_error;

        /* BusyBox wait status zero denotes a successful child exit. */
        if (status != 0)
            saw_child_error = 1;
    }
}

#endif /* TRANSFORMER_CHILD_WAIT_POLICY_H */
