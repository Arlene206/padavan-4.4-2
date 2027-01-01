/* SPDX-License-Identifier: GPL-2.0 */
#ifndef BB_SIGNAL_STATE_POLICY_H
#define BB_SIGNAL_STATE_POLICY_H

#include <signal.h>
#include <stddef.h>

static inline void
bb_signal_state_record(volatile sig_atomic_t *pending, int signo)
{
	if (pending != NULL)
		*pending = (sig_atomic_t)signo;
}

#endif /* BB_SIGNAL_STATE_POLICY_H */
