#ifndef UDPXY_WAITPID_RETRY_POLICY_H
#define UDPXY_WAITPID_RETRY_POLICY_H

#include <errno.h>
#include <sys/types.h>

/* A signal must not make the server abandon ownership of an exited client. */
typedef pid_t (*udpxy_waitpid_fn)(pid_t child, int *status, int options,
                                 void *context);

static inline pid_t
udpxy_waitpid_with_retry(pid_t child, int *status, int options,
                         udpxy_waitpid_fn wait_fn, void *context)
{
    if (!status || !wait_fn) {
        errno = EINVAL;
        return (pid_t)-1;
    }

    for (;;) {
        pid_t result = wait_fn(child, status, options, context);

        if (result >= 0 || errno != EINTR)
            return result;
    }
}

#endif /* UDPXY_WAITPID_RETRY_POLICY_H */
