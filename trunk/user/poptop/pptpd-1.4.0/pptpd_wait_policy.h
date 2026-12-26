#ifndef PPTPD_WAIT_POLICY_H
#define PPTPD_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>

typedef pid_t (*pptpd_waitpid_fn)(pid_t child, int *status, int options);

static inline pid_t
pptpd_waitpid_retry(pid_t child, int *status, int options,
                    pptpd_waitpid_fn waitpid_fn)
{
    pid_t waited;

    if (waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        waited = waitpid_fn(child, status, options);
    } while (waited < 0 && errno == EINTR);

    return waited;
}

static inline int
pptpd_wait_for_child(pid_t child, int *status,
                     pptpd_waitpid_fn waitpid_fn)
{
    pid_t waited;

    if (child <= 0 || waitpid_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    waited = pptpd_waitpid_retry(child, status, 0, waitpid_fn);
    if (waited != child) {
        if (waited >= 0)
            errno = ECHILD;
        return -1;
    }

    return 0;
}

#endif /* PPTPD_WAIT_POLICY_H */
