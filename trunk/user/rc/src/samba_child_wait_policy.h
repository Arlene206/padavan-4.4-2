#ifndef PADAVAN_SAMBA_CHILD_WAIT_POLICY_H
#define PADAVAN_SAMBA_CHILD_WAIT_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "rc_io_retry_policy.h"

typedef pid_t (*samba_child_waitpid_fn)(pid_t child, int *status,
                                       int options, void *context);
typedef int (*samba_child_kill_fn)(pid_t child, int signal_number,
                                   void *context);
typedef int (*samba_child_sigprocmask_fn)(int how, const sigset_t *set,
                                          sigset_t *old_set, void *context);

struct samba_child_wait_ops {
    samba_child_waitpid_fn waitpid_fn;
    samba_child_kill_fn kill_fn;
    samba_child_sigprocmask_fn sigprocmask_fn;
};

/*
 * Wait for one exact child with a bounded EINTR retry budget. If the budget
 * is exhausted, stop that child and collect it before returning: the caller
 * may be about to roll back files that the child could otherwise still write.
 * Signals are blocked only for the final kill/reap window, then the exact
 * prior mask is restored so pending router notifications are delivered.
 */
static inline int
samba_child_wait_for_exit(pid_t child, int *status,
                          const struct samba_child_wait_ops *ops,
                          void *context)
{
    unsigned int interruptions = 0;
    pid_t waited;
    sigset_t all_signals, old_mask;
    int mask_blocked = 0;
    int failure_errno = EINTR;

    if (child <= 0 || !status || !ops || !ops->waitpid_fn ||
        !ops->kill_fn || !ops->sigprocmask_fn) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        waited = ops->waitpid_fn(child, status, 0, context);
        if (waited == child)
            return 0;
        if (waited < 0 && errno == EINTR &&
            rc_io_retry_on_eintr(errno, &interruptions))
            continue;
        if (waited >= 0) {
            errno = ECHILD;
            return -1;
        }
        if (errno != EINTR)
            return -1;
        break;
    }

    /* An interrupt storm must not leave smbpasswd modifying a rolled-back DB. */
    errno = 0;
    if (sigfillset(&all_signals) != 0) {
        failure_errno = errno ? errno : EIO;
    } else {
        errno = 0;
        if (ops->sigprocmask_fn(SIG_BLOCK, &all_signals, &old_mask,
                                context) == 0) {
            mask_blocked = 1;
        } else {
            failure_errno = errno ? errno : EIO;
        }
    }

    if (!mask_blocked) {
        /* Without a signal fence, never risk killing a PID already reaped by
         * a SIGCHLD handler and subsequently reused by an unrelated process.
         * We still must collect the exact child before the caller can roll
         * back its files, so wait for it and propagate the mask error. */
        do {
            waited = ops->waitpid_fn(child, status, 0, context);
        } while (waited < 0 && errno == EINTR);
        if (waited != child && failure_errno == EINTR)
            failure_errno = waited < 0 && errno > 0 ? errno : ECHILD;
        errno = failure_errno;
        return -1;
    }

    /* With SIGCHLD blocked, first distinguish a still-live child from one
     * already collected by a handler before signalling this numeric PID. */
    do {
        waited = ops->waitpid_fn(child, status, WNOHANG, context);
    } while (waited < 0 && errno == EINTR);
    if (waited == child) {
        if (ops->sigprocmask_fn(SIG_SETMASK, &old_mask, NULL, context) != 0)
            failure_errno = errno ? errno : EIO;
        errno = failure_errno;
        return -1;
    }
    if (waited != 0) {
        failure_errno = waited < 0 && errno > 0 ? errno : ECHILD;
        if (ops->sigprocmask_fn(SIG_SETMASK, &old_mask, NULL, context) != 0 &&
            failure_errno == EINTR)
            failure_errno = errno ? errno : EIO;
        errno = failure_errno;
        return -1;
    }

    if (ops->kill_fn(child, SIGKILL, context) != 0 && errno != ESRCH)
        failure_errno = errno ? errno : EIO;

    /* Reaping is mandatory before passdb/config rollback can begin. */
    do {
        waited = ops->waitpid_fn(child, status, 0, context);
    } while (waited < 0 && errno == EINTR);

    if (ops->sigprocmask_fn(SIG_SETMASK, &old_mask, NULL, context) != 0 &&
        failure_errno == EINTR)
        failure_errno = errno ? errno : EIO;

    if (waited != child && failure_errno == EINTR)
        failure_errno = waited < 0 && errno > 0 ? errno : ECHILD;

    errno = failure_errno;
    return -1;
}

#endif /* PADAVAN_SAMBA_CHILD_WAIT_POLICY_H */
