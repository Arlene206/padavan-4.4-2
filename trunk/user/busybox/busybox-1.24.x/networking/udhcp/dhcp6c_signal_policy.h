/* SPDX-License-Identifier: GPL-2.0 */
#ifndef DHCP6C_SIGNAL_POLICY_H
#define DHCP6C_SIGNAL_POLICY_H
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
#endif /* DHCP6C_SIGNAL_POLICY_H */
