#ifndef ZCIP_SHUTDOWN_POLICY_H
#define ZCIP_SHUTDOWN_POLICY_H

#include <signal.h>

/*
 * Latch SIGTERM in the monitor process. The monitor must reap its active
 * script callback before exiting, or that callback can outlive WAN teardown.
 */
static inline void zcip_shutdown_record_signal(
	volatile sig_atomic_t *requested, int signal_number)
{
	if (requested && signal_number == SIGTERM)
		*requested = 1;
}

static inline int zcip_shutdown_is_requested(sig_atomic_t requested)
{
	return requested != 0;
}

#endif
