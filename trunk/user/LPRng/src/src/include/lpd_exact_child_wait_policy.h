#ifndef LPD_EXACT_CHILD_WAIT_POLICY_H
#define LPD_EXACT_CHILD_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>

#define LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES 8U

typedef pid_t (*lpd_exact_child_waitpid_callback)(pid_t child, void *status,
                                                  int options, void *context);

/* Wait for one owned child; repeated signal interruptions are bounded. */
static inline pid_t
lpd_wait_exact_child_with_retry(pid_t child, void *status,
                                lpd_exact_child_waitpid_callback wait_child,
                                void *context)
{
    unsigned int interruptions = 0;
    pid_t waited;

    if (child <= 0 || !status || !wait_child) {
        errno = EINVAL;
        return (pid_t)-1;
    }

    for (;;) {
        errno = 0;
        waited = wait_child(child, status, 0, context);
        if (waited == child)
            return waited;
        if (waited >= 0) {
            errno = ECHILD;
            return (pid_t)-1;
        }
        if (errno != EINTR)
            return (pid_t)-1;
        if (interruptions >= LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return (pid_t)-1;
        }
        ++interruptions;
    }
}

#endif /* LPD_EXACT_CHILD_WAIT_POLICY_H */
