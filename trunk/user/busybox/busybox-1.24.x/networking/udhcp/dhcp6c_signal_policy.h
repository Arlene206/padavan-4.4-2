/* SPDX-License-Identifier: GPL-2.0 */
#ifndef DHCP6C_SIGNAL_POLICY_H
#define DHCP6C_SIGNAL_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <signal.h>
#define DHCP6C_SIGNAL_RESTART  0x01U
#define DHCP6C_SIGNAL_SHUTDOWN 0x02U
typedef struct {
	volatile sig_atomic_t restart;
	volatile sig_atomic_t shutdown;
} dhcp6c_pending_signals;
static inline void
dhcp6c_signal_record(dhcp6c_pending_signals *pending, int signo)
{
	if (pending == NULL)
		return;
	switch (signo) {
	case SIGHUP: pending->restart = 1; break;
	case SIGTERM:
	case SIGQUIT: pending->shutdown = 1; break;
	default: break;
	}
}
static inline unsigned int
dhcp6c_signal_take(dhcp6c_pending_signals *pending)
{
	unsigned int events = 0;
	if (pending == NULL)
		return 0;
	if (pending->restart) events |= DHCP6C_SIGNAL_RESTART;
	if (pending->shutdown) events |= DHCP6C_SIGNAL_SHUTDOWN;
	pending->restart = 0;
	pending->shutdown = 0;
	return events;
}
static inline void
dhcp6c_signal_requeue(dhcp6c_pending_signals *pending, unsigned int events)
{
	if (pending == NULL)
		return;
	if (events & DHCP6C_SIGNAL_RESTART) pending->restart = 1;
	if (events & DHCP6C_SIGNAL_SHUTDOWN) pending->shutdown = 1;
}
static inline int
dhcp6c_signal_shutdown_pending(const dhcp6c_pending_signals *pending)
{
	return pending != NULL && pending->shutdown != 0;
}
typedef int (*dhcp6c_sigprocmask_fn)(int how, const sigset_t *set,
                                     sigset_t *old_set, void *context);

static inline int
dhcp6c_system_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                          void *context)
{
    (void)context;
    return sigprocmask(how, set, old_set);
}

/*
 * -1: blocking failed before consuming flags.
 * -2: restoring the old mask failed; captured flags are requeued and the
 *     caller must fail closed because managed signals may remain blocked.
 */
static inline int
dhcp6c_signal_snapshot_with(dhcp6c_pending_signals *pending,
                            const sigset_t *managed,
                            dhcp6c_sigprocmask_fn mask_fn, void *context,
                            unsigned int *events)
{
    sigset_t oldmask;
    unsigned int captured;
    int saved_errno;

    if (pending == NULL || managed == NULL || mask_fn == NULL ||
        events == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (mask_fn(SIG_BLOCK, managed, &oldmask, context) != 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }

    captured = dhcp6c_signal_take(pending);
    if (mask_fn(SIG_SETMASK, &oldmask, NULL, context) != 0) {
        saved_errno = errno ? errno : EIO;
        dhcp6c_signal_requeue(pending, captured);
        errno = saved_errno;
        return -2;
    }

    *events = captured;
    return 0;
}

#endif /* DHCP6C_SIGNAL_POLICY_H */
