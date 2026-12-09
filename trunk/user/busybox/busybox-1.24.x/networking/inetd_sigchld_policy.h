#ifndef INETD_SIGCHLD_POLICY_H
#define INETD_SIGCHLD_POLICY_H

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/wait.h>

#define INETD_MAX_WAITPID_EINTR_RETRIES 8

/* Bound the wait so a SIGCHLD between flag-check and select cannot be lost. */
#define INETD_SIGCHLD_SELECT_TIMEOUT_SECONDS 1

typedef volatile sig_atomic_t inetd_sigchld_flag;
typedef pid_t (*inetd_waitpid_fn)(pid_t child, int *status, int options);
typedef void (*inetd_child_reaped_fn)(pid_t child, int status, void *opaque);

static inline void
inetd_sigchld_record(inetd_sigchld_flag *pending)
{
    *pending = 1;
}

/* Caller blocks SIGCHLD around take-and-clear to avoid losing a new event. */
static inline int
inetd_sigchld_take(inetd_sigchld_flag *pending)
{
    sig_atomic_t was_pending = *pending;

    *pending = 0;
    return was_pending != 0;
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
