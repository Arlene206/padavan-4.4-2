#ifndef PPPD_SIGNAL_MASK_POLICY_H
#define PPPD_SIGNAL_MASK_POLICY_H

#include <errno.h>
#include <signal.h>

typedef int (*pppd_sigprocmask_fn)(int how, const sigset_t *set,
                                   sigset_t *old_set, void *context);

/*
 * Keep mask changes testable and make ignored syscall failures impossible.
 * The caller decides whether a failure requires a fatal shutdown.
 */
static inline int
pppd_signal_mask_apply_with(int how, const sigset_t *set, sigset_t *old_set,
                            pppd_sigprocmask_fn mask_fn, void *context)
{
    if (set == NULL || mask_fn == NULL ||
        (how != SIG_BLOCK && how != SIG_UNBLOCK && how != SIG_SETMASK)) {
        errno = EINVAL;
        return -1;
    }

    if (mask_fn(how, set, old_set, context) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    return 0;
}

/*
 * Take a coalesced SIGUSR1 toggle while its signal is blocked. The caller
 * applies the returned toggle before unblocking, so a later signal cannot
 * longjmp away and discard the already-consumed request.
 */
static inline int
pppd_signal_toggle_take(sig_atomic_t *pending, sig_atomic_t *taken)
{
    if (pending == NULL || taken == NULL) {
        errno = EINVAL;
        return -1;
    }
    *taken = *pending;
    *pending = 0;
    return 0;
}

static inline int
pppd_system_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                        void *context)
{
    (void)context;
    return sigprocmask(how, set, old_set);
}

static inline int
pppd_signal_mask_apply(int how, const sigset_t *set, sigset_t *old_set)
{
    return pppd_signal_mask_apply_with(how, set, old_set,
                                       pppd_system_sigprocmask, NULL);
}

#endif /* PPPD_SIGNAL_MASK_POLICY_H */
