/*
 * Firefly POSIX signal-mask result handling.
 */
#ifndef FIREFLY_SIGNAL_POLICY_H
#define FIREFLY_SIGNAL_POLICY_H

#include <errno.h>
#include <signal.h>

typedef int (*firefly_signal_mask_fn)(int how, const sigset_t *signal_set,
                                      sigset_t *old_set);

/*
 * pthread_sigmask() returns an error number directly and does not set errno.
 * Normalize that contract for callers which expose POSIX-style errno status.
 */
static inline int
firefly_signal_mask_block_with(const sigset_t *signal_set,
                               firefly_signal_mask_fn mask_fn)
{
    int status;

    if (!signal_set || !mask_fn) {
        errno = EINVAL;
        return -1;
    }

    status = mask_fn(SIG_BLOCK, signal_set, NULL);
    if (status == 0)
        return 0;

    errno = status > 0 ? status : EIO;
    return -1;
}

#endif
