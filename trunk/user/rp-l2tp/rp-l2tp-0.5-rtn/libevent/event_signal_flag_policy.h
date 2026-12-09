#ifndef RP_L2TP_EVENT_SIGNAL_FLAG_POLICY_H
#define RP_L2TP_EVENT_SIGNAL_FLAG_POLICY_H

#include <errno.h>
#include <signal.h>

/* A signal-handler/main-loop handoff must use the standard signal flag type. */
typedef volatile sig_atomic_t rp_l2tp_signal_event_flag;
typedef int (*rp_l2tp_signal_mask_fn)(int how, const sigset_t *set,
                                      sigset_t *old_set, void *context);

static inline int
rp_l2tp_signal_number_valid(int signal_number, int max_signals)
{
    return signal_number > 0 && signal_number < max_signals;
}

static inline int
rp_l2tp_system_signal_mask(int how, const sigset_t *set,
                           sigset_t *old_set, void *context)
{
    (void)context;
    return sigprocmask(how, set, old_set);
}

static inline void
rp_l2tp_signal_event_record(rp_l2tp_signal_event_flag *flag)
{
    *flag = 1;
}

/*
 * Block the corresponding signal across the read/clear pair. Without this
 * bracket a handler can set the flag between the read and clear, losing the
 * new event. A signal delivered after the mask is restored remains pending
 * for the next event-loop turn.
 */
static inline int
rp_l2tp_signal_event_take_with(rp_l2tp_signal_event_flag *flag,
                               int signal_number,
                               rp_l2tp_signal_mask_fn mask_fn,
                               void *context, int *was_pending)
{
    sigset_t signal_set;
    sigset_t previous_mask;
    sig_atomic_t pending;
    int caller_errno;
    int saved_errno;

    if (flag == NULL || mask_fn == NULL || was_pending == NULL ||
        signal_number <= 0) {
        errno = EINVAL;
        return -1;
    }

    caller_errno = errno;
    if (sigemptyset(&signal_set) != 0 ||
        sigaddset(&signal_set, signal_number) != 0)
        return -1;
    if (mask_fn(SIG_BLOCK, &signal_set, &previous_mask, context) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }

    pending = *flag;
    *flag = 0;
    if (mask_fn(SIG_SETMASK, &previous_mask, NULL, context) != 0) {
        saved_errno = errno ? errno : EIO;
        /* Preserve both the captured event and any event recorded meanwhile. */
        if (pending)
            *flag = 1;
        errno = saved_errno;
        return -1;
    }

    *was_pending = pending != 0;
    errno = caller_errno;
    return 0;
}

static inline int
rp_l2tp_signal_event_take(rp_l2tp_signal_event_flag *flag,
                          int signal_number, int *was_pending)
{
    return rp_l2tp_signal_event_take_with(flag, signal_number,
                                          rp_l2tp_system_signal_mask, NULL,
                                          was_pending);
}

#endif /* RP_L2TP_EVENT_SIGNAL_FLAG_POLICY_H */
