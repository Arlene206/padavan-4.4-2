#ifndef RUNSVDIR_SIGNAL_POLICY_H
#define RUNSVDIR_SIGNAL_POLICY_H
#include <errno.h>
#include <signal.h>
typedef volatile sig_atomic_t runsvdir_signal_flags;
#define RUNSVDIR_PENDING_SIGHUP  ((sig_atomic_t)0x01)
#define RUNSVDIR_PENDING_SIGTERM ((sig_atomic_t)0x02)
#define RUNSVDIR_PENDING_SIGUSR1 ((sig_atomic_t)0x04)
#define RUNSVDIR_PENDING_SIGUSR2 ((sig_atomic_t)0x08)
#define RUNSVDIR_PENDING_SIGINT  ((sig_atomic_t)0x10)
static inline sig_atomic_t runsvdir_signal_pending_bit(int signo)
{
    switch (signo) {
    case SIGHUP: return RUNSVDIR_PENDING_SIGHUP;
    case SIGTERM: return RUNSVDIR_PENDING_SIGTERM;
#ifdef SIGUSR1
    case SIGUSR1: return RUNSVDIR_PENDING_SIGUSR1;
#endif
#ifdef SIGUSR2
    case SIGUSR2: return RUNSVDIR_PENDING_SIGUSR2;
#endif
    case SIGINT: return RUNSVDIR_PENDING_SIGINT;
    default: return 0;
    }
}
static inline int runsvdir_record_signal_with(runsvdir_signal_flags *pending, int signo)
{
    sig_atomic_t bit;
    if (!pending) { errno = EINVAL; return -1; }
    bit = runsvdir_signal_pending_bit(signo);
    if (bit == 0) { errno = EINVAL; return -1; }
    *pending = *pending | bit;
    errno = 0;
    return 0;
}
typedef int (*runsvdir_sigprocmask_fn)(int how, const sigset_t *set,
                                      sigset_t *old_set, void *context);
static inline int runsvdir_take_pending_signals_with(
    runsvdir_signal_flags *pending, const sigset_t *handled_signals,
    runsvdir_sigprocmask_fn change_mask, void *context, sig_atomic_t *received)
{
    sigset_t previous_mask;
    sig_atomic_t captured;
    int saved_error;
    if (!pending || !handled_signals || !change_mask || !received) {
        errno = EINVAL; return -1;
    }
    if (change_mask(SIG_BLOCK, handled_signals, &previous_mask, context) != 0) {
        if (errno == 0) errno = EIO;
        return -1;
    }
    captured = *pending;
    *pending = 0;
    if (change_mask(SIG_SETMASK, &previous_mask, NULL, context) != 0) {
        saved_error = errno ? errno : EIO;
        *pending = *pending | captured;
        errno = saved_error;
        return -1;
    }
    *received = captured;
    errno = 0;
    return 0;
}
#endif
