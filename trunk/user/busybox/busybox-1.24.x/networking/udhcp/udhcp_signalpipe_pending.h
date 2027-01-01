/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_SIGNALPIPE_PENDING_H
#define UDHCP_SIGNALPIPE_PENDING_H

#include <signal.h>

struct udhcp_signalpipe_pending {
    volatile sig_atomic_t sigterm;
    volatile sig_atomic_t sigusr1;
    volatile sig_atomic_t sigusr2;
};

static inline void
udhcp_signalpipe_pending_record(struct udhcp_signalpipe_pending *pending,
                                int sig)
{
    if (sig == SIGTERM)
        pending->sigterm = 1;
    else if (sig == SIGUSR1)
        pending->sigusr1 = 1;
    else if (sig == SIGUSR2)
        pending->sigusr2 = 1;
}

/* Caller blocks SIGTERM/SIGUSR1/SIGUSR2 around this take operation. */
static inline int
udhcp_signalpipe_pending_take(struct udhcp_signalpipe_pending *pending)
{
    /*
     * A stop sends SIGUSR2 before SIGTERM. If the pipe is full and both
     * signals overflow into flags, run RELEASE/deconfig before terminating.
     */
    if (pending->sigterm && pending->sigusr2) {
        pending->sigusr2 = 0;
        return SIGUSR2;
    }
    if (pending->sigterm) {
        pending->sigterm = 0;
        return SIGTERM;
    }
    if (pending->sigusr1) {
        pending->sigusr1 = 0;
        return SIGUSR1;
    }
    if (pending->sigusr2) {
        pending->sigusr2 = 0;
        return SIGUSR2;
    }
    return 0;
}

#endif /* UDHCP_SIGNALPIPE_PENDING_H */
