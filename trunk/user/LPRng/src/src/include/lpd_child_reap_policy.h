#ifndef LPD_CHILD_REAP_POLICY_H
#define LPD_CHILD_REAP_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#define LPD_CHILD_REAP_MAX_EINTR_RETRIES 8U

typedef pid_t (*lpd_waitpid_callback)(pid_t child, int *status, int options,
                                      void *context);
typedef void (*lpd_reaped_child_callback)(pid_t child, int status,
                                          void *context);

/* Drain available children in normal process context; bound EINTR retries. */
static inline int
lpd_reap_children_with_retry(lpd_waitpid_callback waitpid_fn,
                             lpd_reaped_child_callback reaped_fn,
                             void *context, unsigned int *reaped_count)
{
    unsigned int interruptions = 0;
    unsigned int reaped = 0;

    if (reaped_count)
        *reaped_count = 0;
    if (!waitpid_fn || !reaped_fn) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        int status = 0;
        pid_t child = waitpid_fn(-1, &status, WNOHANG, context);

        if (child > 0) {
            ++reaped;
            reaped_fn(child, status, context);
            continue;
        }
        if (child == 0 || (child < 0 && errno == ECHILD)) {
            if (reaped_count)
                *reaped_count = reaped;
            return 0;
        }
        if (errno != EINTR) {
            if (reaped_count)
                *reaped_count = reaped;
            return -1;
        }
        if (interruptions >= LPD_CHILD_REAP_MAX_EINTR_RETRIES) {
            if (reaped_count)
                *reaped_count = reaped;
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}


/* Detach a reaped worker before its PID can be observed or reused elsewhere. */
static inline int
lpd_reap_owner_pid_detach(pid_t child, int *owner_pid)
{
    if (!owner_pid || child <= 0) {
        errno = EINVAL;
        return -1;
    }
    if ((pid_t)*owner_pid != child)
        return 0;
    *owner_pid = 0;
    return 1;
}


/* Classify SIGUSR2 without side effects so the handler remains async-safe. */
#define LPD_CHILD_REMOVE_SIGNAL_NONE 0
#define LPD_CHILD_REMOVE_SIGNAL_DEFERRED 1
#define LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE 2

static inline int
lpd_child_remove_signal_action(int worker_fork_pending, pid_t owner_pid)
{
    if (worker_fork_pending)
        return LPD_CHILD_REMOVE_SIGNAL_DEFERRED;
    if (owner_pid > 1)
        return LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE;
    return LPD_CHILD_REMOVE_SIGNAL_NONE;
}

/* A deferred SIGUSR2 may be applied only after the parent publishes the
 * worker PID and its /proc start_time generation. */
static inline int
lpd_child_remove_signal_decision(int pending, pid_t child,
                                 unsigned long long start_time)
{
    if (!pending || child == 0)
        return 0;
    if (child <= 1 || start_time == 0ULL) {
        errno = EINVAL;
        return -1;
    }
    return 1;
}


/*
 * A direct child whose start_time could not be captured may be killed only
 * before the parent reaps it. ESRCH means it has already exited; the pending
 * SIGCHLD path will still perform the normal owner-state cleanup.
 */
static inline int
lpd_untracked_child_kill_result(pid_t child, int kill_status, int kill_error)
{
    if (child <= 1) {
        errno = EINVAL;
        return -1;
    }
    if (kill_status == 0 ||
        (kill_status < 0 && kill_error == ESRCH)) {
        errno = 0;
        return 0;
    }
    errno = kill_error > 0 ? kill_error : EIO;
    return -1;
}

#endif /* LPD_CHILD_REAP_POLICY_H */
