#ifndef PPPD_CHILD_REGISTRY_POLICY_H
#define PPPD_CHILD_REGISTRY_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>

#include "pppd_wait_retry_policy.h"

typedef int (*pppd_child_kill_callback)(pid_t child, int signal_number,
                                        void *context);

/*
 * A forked child must never be left running if its registry allocation fails.
 * Kill and reap that exact child before the caller returns the registration
 * error. Both syscalls have bounded EINTR handling.
 */
static inline int
pppd_child_registry_terminate_untracked(pid_t child,
                                        pppd_child_kill_callback kill_fn,
                                        pppd_waitpid_callback waitpid_fn,
                                        void *context)
{
    unsigned int interruptions = 0;
    int status = 0;
    int kill_status;
    pid_t waited;

    if (child <= 0 || !kill_fn || !waitpid_fn) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        errno = 0;
        kill_status = kill_fn(child, SIGKILL, context);
        if (kill_status == 0)
            break;
        if (kill_status != -1) {
            errno = EIO;
            return -1;
        }
        if (errno == ESRCH)
            break;
        if (errno != EINTR) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (interruptions >= PPPD_WAIT_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }

    waited = pppd_waitpid_with_retry(child, &status, 0, waitpid_fn, context);
    if (waited == child || (waited == -1 && errno == ECHILD))
        return 0;
    if (waited >= 0)
        errno = ECHILD;
    else if (errno == 0)
        errno = EIO;
    return -1;
}

#endif /* PPPD_CHILD_REGISTRY_POLICY_H */
