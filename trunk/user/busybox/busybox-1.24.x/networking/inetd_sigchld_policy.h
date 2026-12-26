#ifndef INETD_SIGCHLD_POLICY_H
#define INETD_SIGCHLD_POLICY_H

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/wait.h>

#define INETD_MAX_WAITPID_EINTR_RETRIES 8

/* Poll bounds the flag-check/select gap for all deferred signals. */
#define INETD_SIGNAL_SELECT_TIMEOUT_SECONDS 1

#define INETD_SIGNAL_CHILD       0x01U
#define INETD_SIGNAL_RELOAD      0x02U
#define INETD_SIGNAL_RETRY       0x04U
#define INETD_SIGNAL_TERMINATE   0x08U

typedef struct {
    volatile sig_atomic_t child;
    volatile sig_atomic_t reload;
    volatile sig_atomic_t retry;
    volatile sig_atomic_t terminate;
} inetd_pending_signals;

typedef pid_t (*inetd_waitpid_fn)(pid_t child, int *status, int options);
typedef void (*inetd_child_reaped_fn)(pid_t child, int status, void *opaque);

typedef int (*inetd_sigprocmask_fn)(int how, const sigset_t *set,
                                    sigset_t *old_set, void *context);

static inline int
inetd_system_sigprocmask(int how, const sigset_t *set,
                         sigset_t *old_set, void *context)
{
    (void)context;
    return sigprocmask(how, set, old_set);
}

static inline int
inetd_signal_mask_block_with(sigset_t *oldmask,
                             inetd_sigprocmask_fn mask_fn, void *context)
{
    sigset_t managed;

    if (oldmask == NULL || mask_fn == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (sigemptyset(&managed) != 0 ||
        sigaddset(&managed, SIGCHLD) != 0 ||
        sigaddset(&managed, SIGHUP) != 0 ||
        sigaddset(&managed, SIGALRM) != 0 ||
        sigaddset(&managed, SIGTERM) != 0 ||
        sigaddset(&managed, SIGINT) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    if (mask_fn(SIG_BLOCK, &managed, oldmask, context) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    return 0;
}

static inline int
inetd_signal_mask_restore_with(const sigset_t *oldmask,
                               inetd_sigprocmask_fn mask_fn, void *context)
{
    if (oldmask == NULL || mask_fn == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (mask_fn(SIG_SETMASK, oldmask, NULL, context) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    return 0;
}

static inline int
inetd_signal_mask_block(sigset_t *oldmask)
{
    return inetd_signal_mask_block_with(oldmask, inetd_system_sigprocmask,
                                        NULL);
}

static inline int
inetd_signal_mask_restore(const sigset_t *oldmask)
{
    return inetd_signal_mask_restore_with(oldmask, inetd_system_sigprocmask,
                                          NULL);
}



static inline void
inetd_signal_record(inetd_pending_signals *pending, int signo)
{
    if (pending == NULL)
        return;

    switch (signo) {
    case SIGCHLD: pending->child = 1; break;
    case SIGHUP: pending->reload = 1; break;
    case SIGALRM: pending->retry = 1; break;
    case SIGTERM:
    case SIGINT: pending->terminate = 1; break;
    default: break;
    }
}

static inline unsigned int
inetd_signal_take(inetd_pending_signals *pending)
{
    unsigned int events = 0;

    if (pending == NULL)
        return 0;
    if (pending->child)
        events |= INETD_SIGNAL_CHILD;
    if (pending->reload)
        events |= INETD_SIGNAL_RELOAD;
    if (pending->retry)
        events |= INETD_SIGNAL_RETRY;
    if (pending->terminate)
        events |= INETD_SIGNAL_TERMINATE;

    pending->child = 0;
    pending->reload = 0;
    pending->retry = 0;
    pending->terminate = 0;
    return events;
}

/*
 * Reap every currently exited child in normal process context. The callback
 * may safely inspect service state, log and update fd sets. Never interpret
 * status when waitpid returns zero, and retry a pass interrupted by signals.
 */
static inline int
inetd_reap_children(inetd_waitpid_fn waitpid_fn,
                    inetd_child_reaped_fn child_reaped_fn,
                    void *opaque)
{
    int reaped = 0;

    if (waitpid_fn == NULL || child_reaped_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        int status = 0;
        unsigned int interruptions = 0;
        pid_t child;

        for (;;) {
            child = waitpid_fn(-1, &status, WNOHANG);
            if (child >= 0 || errno != EINTR)
                break;
            if (interruptions >= INETD_MAX_WAITPID_EINTR_RETRIES)
                return -1;
            ++interruptions;
        }

        if (child > 0) {
            child_reaped_fn(child, status, opaque);
            reaped++;
            continue;
        }

        if (child == 0 || (child < 0 && errno == ECHILD))
            return reaped;

        return -1;
    }
}

#endif /* INETD_SIGCHLD_POLICY_H */
