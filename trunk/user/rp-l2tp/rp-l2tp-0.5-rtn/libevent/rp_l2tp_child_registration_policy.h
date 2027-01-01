#ifndef RP_L2TP_CHILD_REGISTRATION_POLICY_H
#define RP_L2TP_CHILD_REGISTRATION_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>

#include "rp_l2tp_waitpid_policy.h"

typedef int (*rp_l2tp_kill_fn)(pid_t child, int signal_number);

/*
 * A forked pppd child must not outlive the parent without a SIGCHLD owner.
 * Event_HandleChildExit() can fail before inserting the child into the event
 * library's reap table. In that case terminate and synchronously reap the
 * exact child before the caller releases its session/PTY state.
 */
static inline int
rp_l2tp_abort_unregistered_child(pid_t child,
                                 rp_l2tp_kill_fn kill_fn,
                                 rp_l2tp_waitpid_fn waitpid_fn)
{
    int status = 0;
    pid_t waited;

    if (child <= 0 || kill_fn == NULL || waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (kill_fn(child, SIGKILL) != 0 && errno != ESRCH)
        return -1;

    waited = rp_l2tp_waitpid_retry(child, &status, 0, waitpid_fn);
    if (waited == child || (waited < 0 && errno == ECHILD))
        return 0;

    if (waited == 0)
        errno = EIO;
    else if (waited > 0)
        errno = ECHILD;
    return -1;
}

#endif /* RP_L2TP_CHILD_REGISTRATION_POLICY_H */
