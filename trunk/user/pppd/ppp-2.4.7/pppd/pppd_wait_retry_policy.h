#ifndef PADAVAN_PPPD_WAIT_RETRY_POLICY_H
#define PADAVAN_PPPD_WAIT_RETRY_POLICY_H

#include <errno.h>
#include <sys/types.h>

#define PPPD_WAIT_MAX_EINTR_RETRIES 8U

typedef pid_t (*pppd_waitpid_callback)(pid_t child, int *status,
                                      int options, void *context);

/* Bound consecutive waitpid interruptions while preserving normal results. */
static inline pid_t
pppd_waitpid_with_retry(pid_t child, int *status, int options,
                        pppd_waitpid_callback waitpid_fn, void *context)
{
    unsigned int interruptions = 0;
    pid_t waited;

    if (!waitpid_fn) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        waited = waitpid_fn(child, status, options, context);
        if (waited >= 0)
            return waited;
        if (errno != EINTR)
            return -1;
        if (interruptions >= PPPD_WAIT_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}

#endif /* PADAVAN_PPPD_WAIT_RETRY_POLICY_H */
