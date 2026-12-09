#ifndef RP_L2TP_EVENT_SIGNAL_FLAG_POLICY_H
#define RP_L2TP_EVENT_SIGNAL_FLAG_POLICY_H

#include <signal.h>

/* A signal-handler/main-loop handoff must use the standard signal flag type. */
typedef volatile sig_atomic_t rp_l2tp_signal_event_flag;

static inline void
rp_l2tp_signal_event_record(rp_l2tp_signal_event_flag *flag)
{
    *flag = 1;
}

/* Consume a coalesced pending event from normal event-loop context. */
static inline int
rp_l2tp_signal_event_take(rp_l2tp_signal_event_flag *flag)
{
    sig_atomic_t pending = *flag;

    *flag = 0;
    return pending != 0;
}

#endif /* RP_L2TP_EVENT_SIGNAL_FLAG_POLICY_H */
