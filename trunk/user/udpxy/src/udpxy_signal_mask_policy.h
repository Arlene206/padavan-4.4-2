#ifndef UDPXY_SIGNAL_MASK_POLICY_H
#define UDPXY_SIGNAL_MASK_POLICY_H
#include <errno.h>
#include <signal.h>
typedef int (*udpxy_sigprocmask_fn)(int how, const sigset_t *set,
                                    sigset_t *old_set, void *context);
static inline int
udpxy_signal_mask_apply_with(int how, const sigset_t *set, sigset_t *old_set,
                             udpxy_sigprocmask_fn mask_fn, void *context)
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
static inline int
udpxy_system_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                         void *context)
{
    (void)context;
    return sigprocmask(how, set, old_set);
}
static inline int
udpxy_signal_mask_apply(int how, const sigset_t *set, sigset_t *old_set)
{
    return udpxy_signal_mask_apply_with(how, set, old_set,
                                        udpxy_system_sigprocmask, NULL);
}
#endif /* UDPXY_SIGNAL_MASK_POLICY_H */
