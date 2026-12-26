#ifndef TELNETD_SIGCHLD_POLICY_H
#define TELNETD_SIGCHLD_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define TELNETD_MAX_WAITPID_EINTR_RETRIES 8

typedef volatile sig_atomic_t telnetd_sigchld_flag;
typedef pid_t (*telnetd_waitpid_fn)(pid_t child, int *status, int options);
typedef void (*telnetd_child_reaped_fn)(pid_t child, int status, void *opaque);

static inline void
telnetd_sigchld_record(telnetd_sigchld_flag *pending)
{
    if (pending)
        *pending = 1;
}

static inline int
telnetd_sigchld_take(telnetd_sigchld_flag *pending)
{
    sig_atomic_t observed;

    if (!pending)
        return 0;
    observed = *pending;
    *pending = 0;
    return observed != 0;
}

typedef int (*telnetd_sigprocmask_fn)(int how, const sigset_t *set,
                                        sigset_t *old_set, void *context);

static inline int
telnetd_system_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                           void *context)
{
    (void)context;
    return sigprocmask(how, set, old_set);
}

/*
 * Return -1 if blocking failed (the event flag is untouched), or -2 if
 * restoring the caller's mask failed. The latter is fatal to the production
 * dispatcher: continuing could leave SIGCHLD permanently blocked.
 */
static inline int
telnetd_sigchld_snapshot_with(telnetd_sigchld_flag *pending,
                              const sigset_t *chld_set,
                              telnetd_sigprocmask_fn mask_fn, void *context,
                              int *was_pending)
{
    sigset_t old_set;
    sig_atomic_t observed;
    int saved_errno;

    if (!pending || !chld_set || !mask_fn || !was_pending) {
        errno = EINVAL;
        return -1;
    }
    if (mask_fn(SIG_BLOCK, chld_set, &old_set, context) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }

    observed = *pending;
    *pending = 0;
    if (mask_fn(SIG_SETMASK, &old_set, NULL, context) != 0) {
        saved_errno = errno ? errno : EIO;
        if (observed)
            *pending = 1;
        errno = saved_errno;
        return -2;
    }

    *was_pending = observed != 0;
    return 0;
}

static inline int
telnetd_reap_ready_children(telnetd_waitpid_fn waitpid_fn,
                            telnetd_child_reaped_fn child_reaped_fn,
                            void *opaque)
{
    int reaped = 0;

    if (!waitpid_fn || !child_reaped_fn) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        int status = 0;
        unsigned int interruptions = 0;
        pid_t waited;

        for (;;) {
            waited = waitpid_fn(-1, &status, WNOHANG);
            if (waited >= 0 || errno != EINTR)
                break;
            if (interruptions >= TELNETD_MAX_WAITPID_EINTR_RETRIES)
                return -1;
            ++interruptions;
        }

        if (waited > 0) {
            child_reaped_fn(waited, status, opaque);
            ++reaped;
            continue;
        }
        if (waited == 0 || (waited < 0 && errno == ECHILD))
            return reaped;
        return -1;
    }
}

#endif /* TELNETD_SIGCHLD_POLICY_H */
