#ifndef XL2TPD_WAITPID_RETRY_POLICY_H
#define XL2TPD_WAITPID_RETRY_POLICY_H

#include <errno.h>
#include <sys/types.h>

typedef pid_t (*xl2tpd_waitpid_callback)(pid_t child, int *status,
                                        int options);

/*
 * child_handler() is called from the main event loop after SIGCHLD is
 * recorded. A different caught signal can interrupt this nonblocking reap
 * attempt after the SIGCHLD flag has been cleared. Retry EINTR so the exited
 * pppd is not left as an unreaped zombie with no new SIGCHLD notification.
 */
static inline pid_t
xl2tpd_waitpid_with_retry(pid_t child, int *status, int options,
                          xl2tpd_waitpid_callback waitpid_fn)
{
    pid_t result;

    if (!waitpid_fn) {
        errno = EINVAL;
        return -1;
    }

    do {
        result = waitpid_fn(child, status, options);
    } while (result < 0 && errno == EINTR);

    return result;
}

#endif /* XL2TPD_WAITPID_RETRY_POLICY_H */
