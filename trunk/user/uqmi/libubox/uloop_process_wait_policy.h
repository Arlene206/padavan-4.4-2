#ifndef ULOOP_PROCESS_WAIT_POLICY_H
#define ULOOP_PROCESS_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>

#define ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES 8U

typedef pid_t (*uloop_process_waitpid_cb)(pid_t child, int *status,
                                          int options, void *context);

/* Bound consecutive waitpid interruptions without changing normal results. */
static inline pid_t
uloop_process_waitpid_with_retry(pid_t child, int *status, int options,
                                 uloop_process_waitpid_cb waitpid_fn,
                                 void *context, int *retry_exhausted)
{
    unsigned int interruptions = 0;
    pid_t waited;

    if (retry_exhausted)
        *retry_exhausted = 0;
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
        if (interruptions >= ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES) {
            if (retry_exhausted)
                *retry_exhausted = 1;
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}

#endif /* ULOOP_PROCESS_WAIT_POLICY_H */
